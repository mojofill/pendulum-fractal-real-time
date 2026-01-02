#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#define WIDTH 1024
#define HEIGHT 1024

#define PI 3.141592753589

#define RENDER_DIFF 0

#define ERROR 0.0f

unsigned int load_shader(GLenum type, const char *path) {
    FILE *f;
    char *text;
    long len;

    f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "Failed to open shader at path %s\n", path);
        glfwTerminate();
        exit(-1);
    }

    fseek(f, 0, SEEK_END);
    len = ftell(f);
    assert(len > 0);
    fseek(f, 0, SEEK_SET);
    text = calloc(len+1, 1); // +1 for null terminator
    assert(text != NULL);
    fread(text, 1, len, f);
    fclose(f);

    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, (const GLchar* const*) &text, NULL);
    glCompileShader(shader);

    unsigned int compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == 0) {
        fprintf(stderr, "Failed to compile shader at %s\n", path);
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        fprintf(stderr, "Error log:\n%s\n", infoLog);
        glfwTerminate();
        exit(-1);
    }

    free(text);
    return shader;
}

void check_program(GLuint program, const char* name) {
    unsigned int linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == 0) {
        fprintf(stderr, "Failed to link %s program\n", name);
        char infoLog[512];
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        fprintf(stderr, "Error log: \n%s\n", infoLog);
        glfwTerminate();
        exit(-1);
    }

}

struct Data {
    float x, y;
    float angle1, angle2;
    float w1, w2;
    float angle1p, angle2p;
    float w1p, w2p;
    float diff;
    float _pad; // just ask chatgpt for std430 float alignment
};

int main() {
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);

    GLFWwindow *window = glfwCreateWindow(WIDTH, HEIGHT, "Pendulumn Fractal Real Time", NULL, NULL);
    if (window == NULL) {
        fprintf(stderr, "Failed to initialize GLFW window\n");
        glfwTerminate();
        return -1;
    }

    glfwSetWindowPos(window, 100, 50);

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        fprintf(stderr, "Failed to initialize glad\n");
        glfwTerminate();
        return -1;
    }

    size_t vertices_size = (WIDTH + 1) * (HEIGHT + 1) * sizeof(struct Data);

    // every vertex (WIDTH * HEIGHT of them) needs x, y, angle1, angle2, w1, w2 (angular velocity), angle1p, angle1p, w1p, w2p (angular velocity), diff (accumulated)
    // thats 11111111111 => 11 values per vertex
    struct Data *vertices = malloc(vertices_size);
    if (vertices == NULL) {
        fprintf(stderr, "Could not initialize vertices\n");
        glfwTerminate();
        return -1;
    }

    for (int y = 0; y < HEIGHT + 1; y++) {
        for (int x = 0; x < WIDTH + 1; x++) {
            // map x, y -> angle space
            // x, y: WIDTH, HEIGHT -> angle1, angle2: -pi, pi

            struct Data data = (struct Data) {
                .x = 2.f * x/((float) (WIDTH + 1)) - 1.f,
                .y = 2.f * y/((float) (HEIGHT + 1)) - 1.f,
                .angle1 = (2.f * x/((float) (WIDTH + 1)) - 1.f) * PI,
                .angle2 = (2.f * y/((float) (HEIGHT + 1)) - 1.f) * PI,
                .w1 = 0,
                .w2 = 0,
                .angle1p = (2.f * x/((float) (WIDTH + 1)) - 1.f) * PI,
                .angle2p = (2.f * y/((float) (HEIGHT + 1)) - 1.f) * PI,
                .w1p = 0,
                .w2p = 0,
                .diff = 0
            }; // floating point error is already enough LOL i dont even need an error
            vertices[y * (WIDTH + 1) + x] = data;
        }
    }

    unsigned int VAO, VBO;
    
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glGenBuffers(1, &VBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, VBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, vertices_size, vertices, GL_DYNAMIC_DRAW);

    // add to compute shader
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, VBO);

    // struct Data {
    //     float x, y;
    //     float angle1, angle2;
    //     float w1, w2;
    //     float angle1p, angle2p;
    //     float w1p, w2p;
    //     float diff;
    //     float _pad; // just ask chatgpt for std430 float alignment
    // };

    glBindBuffer(GL_ARRAY_BUFFER, VBO); // need to bind to array buffer to the VAO
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(struct Data), (void*) offsetof(struct Data, x));
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(struct Data), (void*) offsetof(struct Data, angle1));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(struct Data), (void*) offsetof(struct Data, w1));
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(struct Data), (void*) offsetof(struct Data, angle1p));
    glVertexAttribPointer(4, 2, GL_FLOAT, GL_FALSE, sizeof(struct Data), (void*) offsetof(struct Data, w1p));
    glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(struct Data), (void*) offsetof(struct Data, diff));
    
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glEnableVertexAttribArray(3);
    glEnableVertexAttribArray(4);
    glEnableVertexAttribArray(5);

    unsigned int screen_program = glCreateProgram();
    glAttachShader(screen_program, load_shader(GL_VERTEX_SHADER, "./shader.vert"));
    glAttachShader(screen_program, load_shader(GL_FRAGMENT_SHADER, "./shader.frag"));
    glLinkProgram(screen_program);
    check_program(screen_program, "screen");

    unsigned int compute_program = glCreateProgram();
    glAttachShader(compute_program, load_shader(GL_COMPUTE_SHADER, "./color_compute.glsl"));
    glLinkProgram(compute_program);
    check_program(compute_program, "colored compute");

    glEnable(GL_PROGRAM_POINT_SIZE);

    while (!glfwWindowShouldClose(window)) {
        glUseProgram(screen_program);

        glUniform1i(glGetUniformLocation(screen_program, "RENDER_DIFF"), RENDER_DIFF);

        glBindVertexArray(VAO);
        glDrawArrays(GL_POINTS, 0, (WIDTH + 1) * (HEIGHT + 1));

        // start computing
        glUseProgram(compute_program);

        glUniform1ui(glGetUniformLocation(compute_program, "WIDTH"), WIDTH);
        glUniform1ui(glGetUniformLocation(compute_program, "HEIGHT"), HEIGHT);

        int gx = (WIDTH + 15) / 16;
        int gy = (HEIGHT + 15) / 16;
        glDispatchCompute(gx, gy, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT | GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();

    return 0;
}
