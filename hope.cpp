//#define STB_IMAGE_IMPLEMENTATION
//#include <stb_image.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <shader.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "models/model.hpp"
#include "light.hpp"
using namespace std;
using namespace glm;


//variables 
mat4 projection, view, model, objmodel, MVP,carobj, mycarmodel,keymodel,phonemodel;
vector<GLuint> Buffers;

// Area definition
struct BoundingArea {
    vec2 min; // minimum x,z coordinates
    vec2 max; // maximum x,z coordinates
};

//booleans of areas
bool StartArea = true;
bool BookArea = false;
bool KeyArea = false;
bool FinishArea = false;
// Check if a point is inside the area
bool istInArea(vec2 point, const BoundingArea& area) {
    return point.x >= area.min.x && point.x <= area.max.x &&
        point.y >= area.min.y && point.y <= area.max.y;
}

BoundingArea start{
    vec2(6.5,2.5),
    vec2(12.,4.)
};

BoundingArea book{
    vec2(3,-13),
    vec2(3.5,-12)
};

BoundingArea key{
    vec2(11.9,33.3),
    vec2(12.1,33.6)
};

BoundingArea finish{
    vec2(8,2),
    vec2(9,3)
};


void updateareas(GLFWwindow* window , vec3& pos) {
    vec2 point;
    point.x = pos.x;
    point.y = pos.z;

    if (StartArea)
    {
        if (!istInArea(point, start)) {
            StartArea = 0; cout << "\033[33m [Help]: You can use your flashlight by clicking the left mouse button! \n\tmove with WASD and Zoom by mouse scrolling! \n \033[0m" << endl;
        }

    }

    if (!KeyArea)
    {
        if (istInArea(point, key)) {
            KeyArea = 1; cout << "\033[32m [Done!]: You've found the car key! \n\tGo back to your car now. \n \033[0m" << endl;
        }

    }

    if (!FinishArea)
    {
        if (istInArea(point, finish) && KeyArea ) {
            FinishArea = 1; cout << "\033[32m [Finish!]: You finally returned back home \n\tYou Won! Press ESC to close the game. \n \033[0m" << endl;
                glfwSetWindowShouldClose(window, true);
        }

    }

    if (!BookArea)
    {
        if (istInArea(point, book)) {
            BookArea = 1; cout << "\033[33m [Hint!]: Oh a book! Interesting Name. Maybe it means something? \n\t search for the 'dark' between the 'lights' \n \033[0m" << endl;
        }

    }

}


// Camera variables-----------------------------------------/
vec3 cameraPos = vec3(9.0f, 0.5f, 3.3f);
vec3 cameraFront = vec3(0.0f, 0.0f, -1.0f);
vec3 cameraUp = vec3(0.0f, 1.0f, 0.0f);
float camerayaw = -90.0f;
float camerapitch = 0.0f;
float fov = 45.0f;
float lastX = 400.0f;  // half of window width
float lastY = 300.0f;  // half of window height
bool firstMouse = true;
float cameraSpeed = 0.03f;

// phone --------/
vec3 phoneOffset = vec3(0.0f, -0.06f, +0.3f);


///light --------------------------------------------------/
vec3 lightColor(0.15f, 0.05f, 0.8f);
vec3 lightPos(5.0f, 5.0f, 5.0f);

LightManager lightManager;

//setstreetlgiths
void setStreetLights() {
    // Constant spotlight attributes
    glm::vec3 direction = glm::vec3(0.f, -1.f, 0.f);
    glm::vec3 color = glm::vec3(1.0f, 0.5f, 0.0f);
    float intensity = 0.8f;
    float innerCutoff = glm::cos(glm::radians(30.0f));
    float outerCutoff = glm::cos(glm::radians(45.0f));
    float y = 1.4f;  // Fixed Y position

    // First group of x and z positions
    float x1[] = { -12.f, -5.f, 5.f, 12.f };
    float z1[] = { -3.2f, 3.1f, 27.2f, 33.5f };

    for (float x : x1) {
        for (float z : z1) {
            SpotLight slight(glm::vec3(x, y, z), direction, color, intensity, innerCutoff, outerCutoff);
            lightManager.addSpotLight(slight);
        }
    }

    // Second group of x and z positions
    float x2[] = { -3.3f, 3.2f };
    float z2[] = { -12.f, -5.f, 5.f, 12.f, 18.f, 25.f, 35.f, 42.f };

    for (float x : x2) {
        for (float z : z2) {
            SpotLight slight(glm::vec3(x, y, z), direction, color, intensity, innerCutoff, outerCutoff);
            lightManager.addSpotLight(slight);
        }
    }
}


// car ------------------------------------------------/
bool wayx = false;
// light Offset values relative to car center
glm::vec3 offsetLeft = glm::vec3(-0.3, 0.4f, 1.05);
glm::vec3 offsetRight = glm::vec3(0.3, 0.4f, 1.05);
glm::vec3 carPosition = glm::vec3(0.0f, 0.0f, 0.0f);
glm::vec3 carDirection = glm::vec3(0.0f, 0.0f, 1.0f);
//carlights
void updateCarSpotlights(mat4 model) {

    vec3 carPos = vec3(model[3][0], model[3][1], model[3][2]);

    vec3 carDirection = (model[0][2] == 0) ? vec3(0., -0.3, 1.) : vec3(1., -0.3, 0.);


    vec3 leftSpotPos = (model[0][2] == 0) ? 
        carPos + offsetLeft : 
        carPos + vec3(rotate(mat4(1.), radians(90.f), vec3(0., 1., 0.)) * vec4(offsetLeft, 1.));

    vec3 rightSpotPos = (model[0][2] == 0) ?
        carPos + offsetRight :
        carPos + vec3(rotate(mat4(1.), radians(90.f), vec3(0., 1., 0.)) * vec4(offsetRight, 1.));

    lightManager.updateSpotLight(1, leftSpotPos, carDirection);
    lightManager.updateSpotLight(2, rightSpotPos, carDirection);

}

void moveCar(mat4& model) {
    float speed = 10.0f;          // Speed of the car
    float resetPosition = -20.0f; // Reset position
    float endPosition = 50.0f;    // End of the area
    // Calculate deltaTime for smooth movement
    static float lastFrameTime = 0.0f;
    float currentFrameTime = glfwGetTime();
    float deltaTime = currentFrameTime - lastFrameTime;
    lastFrameTime = currentFrameTime;
    vec3 modeltoorigin;
    if (wayx) {
        if (model[3][0] > endPosition) {
            modeltoorigin = vec3(-(model[3][0]), 0.0f, (model[3][2]));
            model = translate(model, vec3(-resetPosition, 0.0f, 0.));
            model = rotate(model, radians(90.0f), vec3(0.0f, -1.f, 0.f));
            model = translate(model, modeltoorigin);
            wayx = false;
        }
        else {
            model = translate(model, vec3(0., 0.0f, speed * deltaTime));
        }
    }
    else {
        if (model[3][2] > endPosition) {
            modeltoorigin = vec3(model[3][2], 0.0f, -(model[3][0]));
            model = translate(model, vec3(resetPosition, 0.0f, 0.));
            model = rotate(model, radians(90.0f), vec3(0.0f, 1.f, 0.f));
            model = translate(model, modeltoorigin);


            wayx = true;
        }
        else {
            model = translate(model, vec3(0., 0.0f, speed * deltaTime));
        }
    }
    updateCarSpotlights(model);
}

void HoldModel(mat4& phonemodel,const vec3& rotations, const glm::vec3& cameraPos, const glm::vec3& cameraFront,float camerayaw , float camerapitch) {

    phonemodel = mat4(1.0f);
    // Calculate the position in camera space
    vec3 phonePos = cameraPos +
        normalize(cross(cameraFront, cameraUp)) * phoneOffset.x +  // Right offset
        cameraUp * phoneOffset.y +                                 // Down offset
        cameraFront * phoneOffset.z;                              // Forward offset

    // Move to the camera-relative position
    phonemodel = translate(phonemodel, phonePos);

    // Calculate rotation matrix to match camera orientation
    // We need to rotate the phone to face the same direction as the camera

    float yaw = camerayaw + rotations.x; // Add 90 degrees since model faces Z axis
    float pitch = -camerapitch + rotations.y ; // Invert pitch for correct orientation
    float roll = rotations.z;
    phonemodel = rotate(phonemodel, radians(yaw), vec3(0.0f, -1.0f, 0.0f));
    phonemodel = rotate(phonemodel, radians(pitch), vec3(-1.0f, 0.0f, 0.0f));
    phonemodel = rotate(phonemodel, radians(roll), vec3(0, 0.0f, 1.0f));


}

//variables and structures ----------------------------------/
struct STRVertex
{
    vec3 position;
    vec3 color;
    vec2 texture;
    vec3 normal;
};

struct MESHVertex
{
    vec3 Position;
    vec3 color;
    vec3 Normal;
    vec2 TexCoords;
};



// some functions derthum bah nakas repetetivness brk
void DeleteBuffers() {
    while (!Buffers.empty())
    {
        GLuint buffer = Buffers.back();  // Get the last buffer
        glDeleteBuffers(1, &buffer);    // Delete it as a buffer
        Buffers.pop_back();             // Remove from the vector

        if (!Buffers.empty()) {         // Check again if there is another element
            GLuint vao = Buffers.back(); // Get the last VAO
            glDeleteVertexArrays(1, &vao); // Delete it as a VAO
            Buffers.pop_back();          // Remove from the vector
        }
    }
}

void renderobject(mat4 &model,GLuint &shader) {
    GLuint ModelID = glGetUniformLocation(shader, "model");
    glUniformMatrix4fv(ModelID, 1, GL_FALSE, &model[0][0]);
    MVP = projection * view * model;
    GLuint MatrixID = glGetUniformLocation(shader, "MVP");
    glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVP[0][0]);
}


// load textures for vertices i did manually and not the ones i loaded with models
unsigned int loadTexture(const char* path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    //stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else {
        //debug errors
       // std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

//input *-------------------*-----------

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    ////// ------------ free moving ------------------ ///
    float currentSpeed = cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        currentSpeed *= 2.5f;

    // Flattened camera front vector
    vec3 horizontalFront = cameraFront;
    horizontalFront.y = 0.0f; // Ignore vertical movement
    horizontalFront = normalize(horizontalFront);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += currentSpeed * horizontalFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= currentSpeed * horizontalFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= normalize(cross(horizontalFront, cameraUp)) * currentSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += normalize(cross(horizontalFront, cameraUp)) * currentSpeed;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        cameraPos += cameraUp * currentSpeed;
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        cameraPos -= cameraUp * currentSpeed;

    // Toggle flashlight on left mouse button press
    static bool leftMousePressed = false;
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
        if (!leftMousePressed) {
            lightManager.toggleSpotLight(0);
            leftMousePressed = true;
        }
    }
    else {
        leftMousePressed = false;
    }

        

}

//callbacks

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    const float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    camerayaw += xoffset;
    camerapitch += yoffset;

    if (camerapitch > 89.0f)
        camerapitch = 89.0f;
    if (camerapitch < -89.0f)
        camerapitch = -89.0f;

    vec3 direction;
    direction.x = cos(radians(camerayaw)) * cos(radians(camerapitch));
    direction.y = sin(radians(camerapitch));
    direction.z = sin(radians(camerayaw)) * cos(radians(camerapitch));
    cameraFront = normalize(direction);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    fov -= (float)yoffset;
    if (fov < 1.0f)
        fov = 1.0f;
    if (fov > 45.0f)
        fov = 45.0f;
}

// Set up window and OpenGL context
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

GLFWwindow* setupWindow(int width = 1200, int height = 900) {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    GLFWwindow* window = glfwCreateWindow(width, height, "Losing car key simulator", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        exit(EXIT_FAILURE);
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Could not initialize GLAD" << endl;
    }
    return window;
}


int main() {
    // Set up window and OpenGL context
    GLFWwindow* window = setupWindow();
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Define triangle vertices
    STRVertex vertices[] = {
vec3(1.0f, 1.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f),vec2(1.0f, 1.0f) , vec3(0.0f, .0f, 1.0f),
vec3(-1.0f, 1.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f), vec2(0.0f, 1.0f), vec3(0.0f, .0f, 1.0f),
vec3(-1.0f, -1.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f), vec2(0.0f, 0.0f),vec3(0.0f, .0f, 1.0f),
vec3(-1.0f, -1.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f), vec2(0.f, 0.f),vec3(0.0f, .0f, 1.0f),
vec3(1.0f, -1.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f), vec2(1.0f, 0.0f),vec3(0.0f, .0f, 1.0f),
vec3(1.0f, 1.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f), vec2(1.0f, 1.0f),vec3(0.0f, .0f, 1.0f),

    };
    GLuint VAO, VBO;

    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    Buffers.push_back(VAO);
    Buffers.push_back(VBO);

    //we give sommet
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), &vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(STRVertex), (void*)offsetof(STRVertex, position));
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(STRVertex), (void*)offsetof(STRVertex, color));
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(STRVertex), (void*)offsetof(STRVertex, normal));
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(STRVertex), (void*)offsetof(STRVertex, texture));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glEnableVertexAttribArray(3);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    //sendvertices(vertices,VAO,VBO);

    //shader treatmeent
    GLuint ShaderProgram = LoadShaders("shader/vert.vert", "shader/frag.frag");

    GLuint LightClrID = glGetUniformLocation(ShaderProgram, "lightColor");
    GLuint LightPosID = glGetUniformLocation(ShaderProgram, "lightPos");

    vector<unsigned int> images;
    images.push_back(loadTexture("models/default.png"));
    images.push_back(loadTexture("models/cat.png"));
    //////


    glClearColor(0.0f, 0.0f, 0.1f, 1.0f);

    projection = perspective(radians(45.0f), 4.0f / 3.0f, 0.1f, 100.0f);
    view = lookAt(vec3(0, 0, 5), vec3(0, 0, -5), vec3(0, 1, 0));

    // models ----------------------------------/
    // for manual vertixes
    model = mat4(1.0f);
    
    //cars
    mycarmodel = translate(mat4(1.0f), vec3(8.0f, 0.0f, 2.5f));
    mycarmodel = rotate(mycarmodel, radians(90.0f), vec3(0.0f, 1.f, 0.f));

    carobj = mat4(1.0f);

    //other objects in the scene
    objmodel = translate(mat4(1.0f), vec3(0.0f, 0.0f, 0.0f));
    keymodel = translate(mat4(1.0f), vec3(12.0f, 0.11f, 33.5f));
    phonemodel = mat4(1.0f);


   
    GLuint MatrixID;
    GLuint ModelID;
    Model street("models/road-intersection/textures/street.obj");
    Model sky("models/wallnsky/sky.obj");
    Model walls("models/wallnsky/walls.obj");
    Model SL("models/street-light/Street Light.obj");
    Model phone("models/Galaxy/phone.obj");
    Model car("models/car3/car.obj");
    Model mycar("models/car3/redcar.obj");
    Model key("models/key/textures/mftah.obj");
    Model book("models/book/book.obj");

    // spotlights definitions
    // Create flashlight (spotlight) attached to camera
    SpotLight flashlight(
        cameraPos,                   // position
        cameraFront,                       // direction
        glm::vec3(1.0f, 1.0f, 1.0f),       // color
        1.0f,                              // intensity
        glm::cos(glm::radians(12.5f)),     // inner cutoff
        glm::cos(glm::radians(17.5f))      // outer cutoff
    );

    lightManager.addSpotLight(flashlight);
    lightManager.toggleSpotLight(0);


    // Spotlightsofcar
    SpotLight leftSpotlight(
        carPosition + offsetLeft,  // Left spotlight position
        carDirection,              // Direction facing forward
        glm::vec3(1.0f, 1.0f, 1.0f),  // White color
        0.8f,                        // Intensity
        glm::cos(glm::radians(12.5f)),  // Inner cutoff
        glm::cos(glm::radians(17.5f))   // Outer cutoff
    );

    SpotLight rightSpotlight(
        carPosition + offsetRight, // Right spotlight position
        carDirection,              // Direction facing forward
        glm::vec3(1.0f, 1.0f, 1.0f),  // White color
        0.8f,                        // Intensity
        glm::cos(glm::radians(12.5f)),  // Inner cutoff
        glm::cos(glm::radians(17.5f))   // Outer cutoff
    );

    // Add them to the light manager
    lightManager.addSpotLight(leftSpotlight);
    lightManager.addSpotLight(rightSpotlight);

    setStreetLights(); // 32 light + 3 = 35
    lightManager.toggleSpotLight(18);
    //affichage
    while (!glfwWindowShouldClose(window)) {
        processInput(window);
        glUseProgram(ShaderProgram);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUniform3fv(LightClrID, 1, &lightColor[0]);
        glUniform3fv(LightPosID, 1, &lightPos[0]);
        lightManager.updateSpotLight(0, cameraPos, cameraFront);
        lightManager.updateShaderUniforms(ShaderProgram);

        projection = perspective(radians(fov), 4.0f / 3.0f, 0.1f, 150.0f);
        view = lookAt(cameraPos, cameraPos + cameraFront, cameraUp);


        //glBindTexture(GL_TEXTURE_2D, images[1]);
        //glUniform1i(glGetUniformLocation(ShaderProgram, "texture_diffuse1"), 0);
        //renderobject(model, ShaderProgram);

        //glBindVertexArray(VAO);
        //glDrawArrays(GL_TRIANGLES, 0, 6);
        //glBindVertexArray(0);
        //glBindTexture(GL_TEXTURE_2D, 0);


        ////parrt2 : the 3d stuff
        updateareas(window,cameraPos);
        
        // phone
        if (StartArea) {
            HoldModel(phonemodel,vec3(90.f,0.f,0.f) , cameraPos, cameraFront, camerayaw, camerapitch);
            renderobject(phonemodel, ShaderProgram);
            phone.Draw(ShaderProgram);
        }
        //key
        if (KeyArea) HoldModel(keymodel, vec3(-270.f, -180.f, 180.f), cameraPos, cameraFront, camerayaw, camerapitch);
        renderobject(keymodel, ShaderProgram);
        key.Draw(ShaderProgram);

        //red car
        renderobject(mycarmodel, ShaderProgram);
        mycar.Draw(ShaderProgram);
        // the rest of models
        renderobject(objmodel,ShaderProgram);
        book.Draw(ShaderProgram);
        street.Draw(ShaderProgram);
        walls.Draw(ShaderProgram);
        SL.Draw(ShaderProgram);
        sky.Draw(ShaderProgram);

        //bluecar (animated)
       moveCar(carobj);
       renderobject(carobj, ShaderProgram);
       lightManager.updateShaderUniforms(ShaderProgram);
       car.Draw(ShaderProgram);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    DeleteBuffers();    
    glfwDestroyWindow(window);
    glfwTerminate();
}
