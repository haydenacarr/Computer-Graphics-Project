#define GL_SILENCE_DEPRECATION

#include <GL/glew.h>
#include <SDL2/SDL.h>
#include <iostream>

#define BUFFER_OFFSET(i) ((void *)(i))

// Vertex Shader (for convenience, it is defined in the main here, but we will be using text files for shaders in future)
// Note: Input to this shader is the vertex positions that we specified for the triangle.
// Note: gl_Position is a special built-in variable that is supposed to contain the vertex position (in X, Y, Z, W)
// Since our triangle vertices were specified as vec3, we just set W to 1.0.

static const char* pVS = "                                                    \n\
#version 330                                                                  \n\
                                                                              \n\
layout (location = 0) in vec3 vPosition;															  \n\
layout (location = 1) in vec4 vColor;																  \n\
out vec4 color;																 \n\
                                                                              \n\
                                                                               \n\
void main()                                                                     \n\
{                                                                                \n\
    gl_Position = vec4(vPosition.x, vPosition.y, vPosition.z, 1.0);  \n\
	color = vColor;							\n\
}";

// Fragment Shader
// Note: no input in this shader, it just outputs the colour of all fragments, in this case set to red (format: R, G, B, A).
static const char* pFS = "                                              \n\
#version 330                                                            \n\
																		\n\
in vec4 color;														\n\
out vec4 FragColor;                                                      \n\
                                                                          \n\
void main()                                                               \n\
{                                                                          \n\
	FragColor = vec4(color.r, color.g, color.b, 1.0);									 \n\
}";

// Fragment Shader 2 - made for lab 1
static const char* pFS2 = "                                              \n\
#version 330                                                            \n\
																		\n\
in vec4 color;														\n\
out vec4 FragColor;                                                      \n\
                                                                          \n\
void main()                                                               \n\
{                                                                          \n\
	FragColor = vec4(1.0, 0.5, 0.0, 1.0);									 \n\
}";

// Lab2: Exercise 1 – Flat Colour || Done
static const char* pFSL2E1 = "                                              \n\
#version 330                                                            \n\
																		\n\
in vec4 color;														\n\
out vec4 FragColor;                                                      \n\
                                                                          \n\
void main()                                                               \n\
{                                                                          \n\
	FragColor = vec4(1.0, 1.0, 0.0, 1.0);									 \n\
}";

// Lab2: Exercise 2 – Vertex-Coloured Interpolation || Done
static const char* pFSL2E2 = "                                              \n\
#version 330                                                            \n\
																		\n\
in vec4 color;														\n\
out vec4 FragColor;                                                      \n\
                                                                          \n\
void main()                                                               \n\
{                                                                          \n\
	FragColor = vec4(color.r, color.g, color.b, 1.0);									 \n\
}";

// Lab2: Exercise 3 – Procedural Gradient || WIP
static const char* pFSL2E3 = "                                              \n\
#version 330                                                            \n\
																		\n\
in vec4 color;														\n\
out vec4 FragColor;                                                      \n\
                                                                          \n\
void main()                                                               \n\
{                                                                          \n\
	FragColor = vec4(mod(color.r, 0.35), mod(color.g, 0.25), mod(color.b, 0.15), 1.0);									 \n\
}";

// Lab2: Exercise 4 – Animated Colour || WIP
static const char* pFSL2E4 = "                                              \n\
#version 330                                                            \n\
																		\n\
in vec4 color;														\n\
out vec4 FragColor;                                                      \n\
                                                                          \n\
void main()                                                               \n\
{                                                                          \n\
	FragColor = vec4(1.0, 0.5, 0.0, 1.0);									 \n\
}";

// Lab2: Exercise 5 – Simple Pattern || WIP
static const char* pFSL2E5 = "                                              \n\
#version 330                                                            \n\
																		\n\
in vec4 color;														\n\
out vec4 FragColor;                                                      \n\
                                                                          \n\
void main()                                                               \n\
{                                                                          \n\
	FragColor = vec4(1.0, 0.5, 0.0, 1.0);									 \n\
}";

namespace Engine :: Renderer :: Core {
    static void AddShader(GLuint ShaderProgram, const char* pShaderText, GLenum ShaderType) {
        // create a shader object
        GLuint ShaderObj = glCreateShader(ShaderType);

        if (ShaderObj == 0) {
            fprintf(stderr, "Error creating shader type %d\n", ShaderType);
            exit(0);
        }
        // Bind the source code to the shader, this happens before compilation
        glShaderSource(ShaderObj, 1, (const GLchar**)&pShaderText, NULL);
        // compile the shader and check for errors
        glCompileShader(ShaderObj);
        GLint success;
        // check for shader related errors using glGetShaderiv
        glGetShaderiv(ShaderObj, GL_COMPILE_STATUS, &success);
        if (!success) {
            GLchar InfoLog[1024];
            glGetShaderInfoLog(ShaderObj, 1024, NULL, InfoLog);
            fprintf(stderr, "Error compiling shader type %d: '%s'\n", ShaderType, InfoLog);
            exit(1);
        }
        // Attach the compiled shader object to the program object
        glAttachShader(ShaderProgram, ShaderObj);
    }

    // I added a fs argument to make the compilation of multiple programs with different fragment shaders possible - made for lab 1
    GLuint CompileShaders(const char* &fs) {
	    //Start the process of setting up our shaders by creating a program ID
	    //Note: we will link all the shaders together into this ID
	    GLuint shaderProgramID = glCreateProgram();
	    if (shaderProgramID == 0) {
		    fprintf(stderr, "Error creating shader program\n");
		    exit(1);
	    }

	    // Create two shader objects, one for the vertex, and one for the fragment shader
	    AddShader(shaderProgramID, pVS, GL_VERTEX_SHADER);
	    AddShader(shaderProgramID, fs, GL_FRAGMENT_SHADER);

	    GLint Success = 0;
	    GLchar ErrorLog[1024] = { 0 };


	    // After compiling all shader objects and attaching them to the program, we can finally link it
	    glLinkProgram(shaderProgramID);
	    // check for program related errors using glGetProgramiv
	    glGetProgramiv(shaderProgramID, GL_LINK_STATUS, &Success);
	    if (Success == 0) {
		    glGetProgramInfoLog(shaderProgramID, sizeof(ErrorLog), NULL, ErrorLog);
		    fprintf(stderr, "Error linking shader program: '%s'\n", ErrorLog);
		    exit(1);
	    }

	    // program has been successfully linked but needs to be validated to check whether the program can execute given the current pipeline state
		GLuint dummyVAO;
		glGenVertexArrays(1, &dummyVAO);
		glBindVertexArray(dummyVAO);
		glValidateProgram(shaderProgramID);
		glGetProgramiv(shaderProgramID, GL_VALIDATE_STATUS, &Success);
		if (!Success) {
        glGetProgramInfoLog(shaderProgramID, sizeof(ErrorLog), NULL, ErrorLog);
        fprintf(stderr, "Invalid shader program: '%s'\n", ErrorLog);
        exit(1);
		}
		glBindVertexArray(0);
		glDeleteVertexArrays(1, &dummyVAO);
	    // Finally, use the linked shader program
	    // Note: this program will stay in effect for all draw calls until you replace it with another or explicitly disable its use
	    glUseProgram(shaderProgramID);
	    return shaderProgramID;
    }
};

namespace Engine :: Renderer {
    GLuint generateObjectBuffer(GLfloat vertices[], GLfloat colors[]) {
        GLuint numVertices = 3;
        // Genderate 1 generic buffer object, called VBO
        GLuint VBO;
        glGenBuffers(1, &VBO);
        // In OpenGL, we bind (make active) the handle to a target name and then execute commands on that target
        // Buffer will contain an array of vertices
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        // After binding, we now fill our object with data, everything in "Vertices" goes to the GPU
        glBufferData(GL_ARRAY_BUFFER, numVertices * 7 * sizeof(GLfloat), NULL, GL_STATIC_DRAW);
        // if you have more data besides vertices (e.g., vertex colours or normals), use glBufferSubData to tell the buffer when the vertices array ends and when the colors start
        glBufferSubData(GL_ARRAY_BUFFER, 0, numVertices * 3 * sizeof(GLfloat), vertices);
        glBufferSubData(GL_ARRAY_BUFFER, numVertices * 3 * sizeof(GLfloat), numVertices * 4 * sizeof(GLfloat), colors);

        return VBO;
    }

    // Generates a VAO and returns it -- made for lab 1
    GLuint generateObjectArray(GLuint VBO, GLfloat vertices[]) {
        GLuint numVertices = 3;
        GLuint VAO;
        glGenVertexArrays(1, &VAO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, numVertices * 3 * sizeof(GLfloat), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        return VAO;
    }

    // Generates a VAO and returns it -- made for lab 2
    GLuint generateObjectArrayColour(GLuint VBO, GLfloat vertices[]) {
        GLuint numVertices = 3;
        GLuint VAO;
        glGenVertexArrays(1, &VAO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, numVertices * 6 * sizeof(GLfloat), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	return VAO;
    }

    void linkCurrentBuffertoShader(GLuint shaderProgramID) {
        GLuint numVertices = 3;
        // find the location of the variables that we will be using in the shader program
        GLuint positionID = glGetAttribLocation(shaderProgramID, "vPosition");
        GLuint colorID = glGetAttribLocation(shaderProgramID, "vColor");
        // Have to enable this
        glEnableVertexAttribArray(positionID);
        // Tell it where to find the position data in the currently active buffer (at index positionID)
        glVertexAttribPointer(positionID, 3, GL_FLOAT, GL_FALSE, 0, 0);
        // Similarly, for the color data.
        glEnableVertexAttribArray(colorID);
        glVertexAttribPointer(colorID, 4, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(numVertices * 3 * sizeof(GLfloat)));
    }
};

GLuint VAO;
GLuint VAO2;
GLuint shaderProgramID;
GLuint shaderProgramID2;

void display() {
	glClear(GL_COLOR_BUFFER_BIT);
	// I use glUseProgram to swap between shader programs
	glUseProgram(shaderProgramID);
	glBindVertexArray(VAO);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glUseProgram(shaderProgramID2);
	glBindVertexArray(VAO2);
	glDrawArrays(GL_TRIANGLES, 0, 3);
}

void init() {
	// Changed to contain XYZRGB for use in Lab 2
	GLfloat vertices[] = { -0.5f, -0.0f, 0.0f,     1.0f, 1.0f, 0.0f,
						   -0.25f, 0.5f, 0.0f,	   1.0f, 0.0f, 0.0f,
						   -0.0f, 0.0f, 0.0f,      0.0f, 1.0f, 1.0f };

	// Hardcoded vertices made for the second triangle - made for lab 1
	GLfloat vertices2[] = { 0.5f, -0.0f, 0.0f,
		0.25f, 0.5f, 0.0f,
		0.0f, 0.0f, 0.0f };

	// Create a color array that identfies the colors of each vertex (format R, G, B, A)
	GLfloat colors[] = { 0.0f, 1.0f, 0.0f, 1.0f,
			1.0f, 0.0f, 0.0f, 1.0f,
			1.0f, 0.0f, 1.0f, 1.0f };
	// Set up the shaders
	shaderProgramID = Engine::Renderer::Core::CompileShaders(pFSL2E3);
	shaderProgramID2 = Engine::Renderer::Core::CompileShaders(pFSL2E2);
	// Put the vertices and colors into a vertex buffer object
	GLuint VBO = Engine::Renderer::generateObjectBuffer(vertices, colors);
	VAO = Engine::Renderer::generateObjectArrayColour(VBO, vertices);

	GLuint VBO2 = Engine::Renderer::generateObjectBuffer(vertices2, colors);
	VAO2 = Engine::Renderer::generateObjectArray(VBO2, vertices2);
}

int main(int argc, char* argv[]) {
    // Unused parameter suppression for SDL main compatibility
    (void)argc; (void)argv;

    // Initialize SDL Video subsystem
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return -1;
    }

    // Request OpenGL 4.1 Core Profile (Highest supported native macOS profile)
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    // Create Window with OpenGL Support
    SDL_Window* window = SDL_CreateWindow(
        "CG",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        800, 600,
        SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI
    );

    if (!window) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return -1;
    }

    // Create OpenGL Context bound to the window
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        std::cerr << "OpenGL context could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    // Initialize GLEW (Must happen AFTER context creation)
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error initializing GLEW: " << glewGetErrorString(err) << std::endl;
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    // Print Diagnostics
    std::cout << "OpenGL Vendor:   " << glGetString(GL_VENDOR) << std::endl;
    std::cout << "OpenGL Renderer: " << glGetString(GL_RENDERER) << std::endl;
    std::cout << "OpenGL Version:  " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL Version:    " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    // Main Loop Flag & Event Handler
    bool quit = false;
    SDL_Event e;

    init();
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT ||
               (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) {
                quit = true;
            }
        }

        display();

        // Swap Window buffers
        SDL_GL_SwapWindow(window);
    }

    // Cleanup resources cleanly
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
