#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <learnopengl/shader_m.h>

#include "Ecs.h"
#include "PhysicsSystem.h"
#include "Renderer.h"
#include "Block.h"

#include <iostream>
#include "utils.h"

#include "Texture.h"
#include "terrain/Plains.h"
#include "terrain/Hills.h"
#include "terrain/Platform.h"

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void imgui_mouse_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void processInput(GLFWwindow *window, bool *cursorOn);
int calculateFPS(float deltaTime);
float calculateMemUsage();
void renderText(Shader &shader, std::string text, float x, float y, float scale,
                glm::vec3 color);

void createMovingBlocksWave(ChunkMesh<float> *entityMesh, float deltaTime);
void createMovingBlocksRandom(ChunkMesh<float> *entityMesh, float deltaTime);


// timing
float deltaTime = 0.0f; // time between current frame and last frame
float lastFrame = 0.0f;

// key press map
std::unordered_map<int, bool> keyPressMap;

// Terrain chunk manager
ChunkManager *chunkManager;
// Global coordinator
Coordinator gCoordinator;

// Player entity: the camera follows it unless noclip is on (toggle with F)
Entity player;
bool noclip = false;
// world units - a block is Block::BLOCK_RENDER_SIZE (2) units wide
const glm::vec3 PLAYER_HALF_EXTENTS = glm::vec3(0.6f, 1.8f, 0.6f);
const glm::vec3 PLAYER_EYE_OFFSET = glm::vec3(0.0f, 1.5f, 0.0f);
const glm::vec3 PLAYER_SPAWN = glm::vec3(0.0f, 10.0f, 0.0f);
const float PLAYER_GRAVITY = -50.0f;
const float WALK_SPEED = 9.0f;
const float JUMP_SPEED = 16.0f;


const int FPS_HISTORY_CAP = 5000;
const int MEM_HISTORY_CAP = 5000;
std::vector<float> fpsHistory;
std::vector<float> memHistory;






int main() {
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    // --------------------
    GLFWwindow *window =
        glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "woksol", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(0);

    // imgui!!!
    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |=
        ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
    io.ConfigFlags |=
        ImGuiConfigFlags_NavEnableGamepad; // Enable Gamepad Controls
    // io.ConfigFlags |= ImGuiConfigFlags_DockingEnable; // IF using Docking
    // Branch

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(
        window, true); // Second param install_callback=true will install GLFW
                       // callbacks and chain to existing ones.
    ImGui_ImplOpenGL3_Init(nullptr);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // tell GLFW to capture our mouse
    bool cursorOn = false;
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // build and compile shader programs
    // ------------------------------------
    Shader *terrainShader =
        new Shader("src/shaders/terrain.vert", "src/shaders/terrain.frag");
    Shader *defaultShader =
        new Shader("src/shaders/shader.vert", "src/shaders/shader.frag");
    Shader *blockShader = 
        new Shader("src/shaders/basic.vert", "src/shaders/basic.frag");

    // define renderers
    // -----------------------------
    Renderer<int> * chunkRenderer = new ChunkRenderer();
    Renderer<float> * blockRenderer = new BlockRenderer();



    // code for creating a seperate block mesh and adding a block 
    // this needs to be addressed in major refactor
    // -------------------------------------------------------------

    // add a block to block renderer
    ChunkMesh<float> blockMesh;
    // this should be part of class
    blockMesh.vertexCount = 0;  // make set up code, refactor
    blockMesh.triangleCount = 0;    // make set up code, refactor - change to index count
    blockMesh.vaoId = 0; // Initialize VAO ID
    blockMesh.vboId = nullptr; // Initialize VBO ID pointer

    blockMesh.vertices = (float *)malloc(151200 * sizeof(float));   //allocate space
    blockMesh.indices = (unsigned int *)malloc(32400 * sizeof(unsigned int));

    // Block::creatColourCube(glm::vec3(0.0f, 5.0f, 0.0f),
    //                        glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.5f, 0.5f),
    //                        blockMesh.vertices, blockMesh.indices,
    //                        &(blockMesh.vertexCount), &(blockMesh.triangleCount));

    createMovingBlocksRandom(&blockMesh, 0.0f);


    blockRenderer->upload(&(blockMesh.vaoId), &(blockMesh.vboId), 
        blockMesh.vertices, blockMesh.vertexCount, blockMesh.indices, blockMesh.triangleCount, true);
    



    // load textures
    // -----------------------------
    Texture blockTextures("src/textures/terrain.png", 16, 16);
    blockTextures.bindTexture(0);
    terrainShader->use();
    terrainShader->setInt("texture1", 0);   // set texture1 in shader to binded texture #0
    terrainShader->setFloat("texWidth", (1.0f / (float) blockTextures.atlasCols));
    terrainShader->setFloat("texHeight", (1.0f / (float) blockTextures.atlasRows));


    // optional: back face culling
    glEnable(GL_CULL_FACE);   // Enable backface culling
	glCullFace(GL_BACK);      // Cull back faces
	glFrontFace(GL_CCW);   


    char fpsStr[32] = "FPS: 0";
    char memStr[32];

    // define terrain generator
    // -----------------------------
    TerrainGenerator *terrainGenerator = new TerrainGenerator(Chunk::CHUNK_SIZE, 0);
    // Use custom terrain generator
    // TerrainGenerator * terrainGenerator = new HillsTerrainGenerator(Chunk::CHUNK_SIZE, 1337);


    // initialize coordinator
    chunkManager = new ChunkManager(4, 3, terrainShader, chunkRenderer, terrainGenerator);
    gCoordinator.Init(chunkManager);

    // generate terrain
    gCoordinator.mChunkManager->pregenerateChunks();

    gCoordinator.RegisterComponent<Gravity>();
    gCoordinator.RegisterComponent<RigidBody>();
    gCoordinator.RegisterComponent<Transform>();
    gCoordinator.RegisterComponent<BoxCollider>();

    auto physicsSystem = gCoordinator.RegisterSystem<PhysicsSystem>();
    physicsSystem->respawnPosition = PLAYER_SPAWN;

    Signature signature;
    signature.set(gCoordinator.GetComponentType<Gravity>());
    signature.set(gCoordinator.GetComponentType<RigidBody>());
    signature.set(gCoordinator.GetComponentType<Transform>());
    gCoordinator.SetSystemSignature<PhysicsSystem>(signature);

    std::vector<Entity> entities(MAX_ENTITIES);

    // create the player entity - the camera sits at its eyes
    entities[0] = gCoordinator.CreateEntity();
    gCoordinator.AddComponent(entities[0],
                              Gravity{glm::vec3(0.0f, PLAYER_GRAVITY, 0.0f)});
    gCoordinator.AddComponent(
        entities[0],
        RigidBody{glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 0.0f)});

    gCoordinator.AddComponent(
        entities[0], Transform{.position = PLAYER_SPAWN,
                               .rotation = glm::vec3(0.0f, 0.0f, 0.0f),
                               .scale = glm::vec3(1.0f, 1.0f, 1.0f)});
    gCoordinator.AddComponent(entities[0],
                              BoxCollider{.halfExtents = PLAYER_HALF_EXTENTS});

    player = entities[0];

    // render loop
    // -----------

    while (!glfwWindowShouldClose(window)) {
        // per-frame time logic
        // --------------------
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // input
        // -----
        // Process inputs for movement and debugging
        processInput(window, &cursorOn);

        // physics: move entities and resolve terrain collisions
        physicsSystem->Update(deltaTime);

        // the camera follows the player's eyes unless flying in noclip
        if (!noclip) {
            gCoordinator.mCamera.cameraPos =
                gCoordinator.GetComponent<Transform>(player).position +
                PLAYER_EYE_OFFSET;
        }
        gCoordinator.mCamera.frustum =
            createFrustumFromCamera(gCoordinator.mCamera);

        // Press r to hot reload shaders
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
            // Reload terrainShader and set it to use texture1 (terrain textures)
            terrainShader->reloadShader("src/shaders/terrain.vert",
                                        "src/shaders/terrain.frag");
            terrainShader->use();
            terrainShader->setInt("texture1", 0);
            terrainShader->setFloat("texWidth", (1.0f / (float)blockTextures.atlasCols));
            terrainShader->setFloat("texHeight", (1.0f / (float)blockTextures.atlasRows));
            // Reload defaultShader and blockShader
            defaultShader->reloadShader("src/shaders/shader.vert",
                                        "src/shaders/shader.frag");
            blockShader->reloadShader("src/shaders/basic.vert",
                                        "src/shaders/basic.frag");
        }

        // render
        // ------
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // update
        gCoordinator.mChunkManager->update(deltaTime, gCoordinator.mCamera);
        // get player deets
        RigidBody playerRB = gCoordinator.GetComponent<RigidBody>(player);
        Transform playerTrans = gCoordinator.GetComponent<Transform>(player);
        BoxCollider playerCollider =
            gCoordinator.GetComponent<BoxCollider>(player);

        // render
        gCoordinator.mChunkManager->render(gCoordinator.mCamera);
        
        // TODO: render the "player" entity
        // defaultShader->use();
        // glUseProgram(0);

        // recreate the block mesh for current time

        blockMesh.vertexCount = 0;  // reset vertex count
        blockMesh.triangleCount = 0;    // reset triangle count

        createMovingBlocksRandom(&blockMesh, deltaTime);

        blockRenderer->update(&(blockMesh.vaoId), blockMesh.vboId, 
                                    blockMesh.vertices, blockMesh.vertexCount, 
                                    blockMesh.indices, blockMesh.triangleCount);



        // render the block
        blockRenderer->draw(gCoordinator.mCamera, &(blockMesh.vaoId), blockMesh.vboId,
                            blockMesh.vertices, blockMesh.vertexCount,
                            blockMesh.indices, blockMesh.triangleCount,
                            blockShader, glm::vec3(0.0f, 0.0f, 0.0f));



        // Calculate  FPS
        int fps = calculateFPS(deltaTime);
        float mem = calculateMemUsage();
        if (fps != -1) {
            std::sprintf(fpsStr, "FPS: %d", fps);
        }
        std::sprintf(memStr, "RAM: %f MB", mem / 1000000);

        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always,
                                ImVec2(0.0f, 0.0f));
        ImGuiWindowFlags statsFlags =
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
        statsFlags |= ImGuiWindowFlags_NoMove;
        bool active = true;
        ImGui::Begin("Stats", &active, statsFlags);
        ImGui::Text("%s", fpsStr);
        ImGui::Text("%s", memStr);
        ImGui::Separator();
        // Ends the window
        ImGui::End();

        ImGui::Begin("Player");
        ImGui::Text("mode: %s (F to toggle)", noclip ? "noclip" : "walk");
        ImGui::Text("on ground: %s", playerCollider.onGround ? "yes" : "no");
        ImGui::Text("velocity: (%.2f, %.3f, %.3f)", playerRB.velocity.x,
                    playerRB.velocity.y, playerRB.velocity.z);
        ImGui::Text("position: (%.2f, %.3f, %.3f)", playerTrans.position.x,
                    playerTrans.position.y, playerTrans.position.z);
        ImGui::End();

        ImGui::Begin("Camera");
        ImGui::Text("fov: %.2f", gCoordinator.mCamera.fov);
        ImGui::Text("pos: (%.2f, %.3f, %.3f)", gCoordinator.mCamera.cameraPos.x,
                    gCoordinator.mCamera.cameraPos.y,
                    gCoordinator.mCamera.cameraPos.z);
        ImGui::Text("left: (%.2f, %.3f, %.3f)",
                    gCoordinator.mCamera.cameraLeft.x,
                    gCoordinator.mCamera.cameraLeft.y,
                    gCoordinator.mCamera.cameraLeft.z);
        ImGui::Text("right: (%.2f, %.3f, %.3f)",
                    gCoordinator.mCamera.cameraRight.x,
                    gCoordinator.mCamera.cameraRight.y,
                    gCoordinator.mCamera.cameraRight.z);
        ImGui::Text("up: (%.2f, %.3f, %.3f)", gCoordinator.mCamera.cameraUp.x,
                    gCoordinator.mCamera.cameraUp.y,
                    gCoordinator.mCamera.cameraUp.z);
        ImGui::Text("frustum:");
        ImGui::Text("left d = %.2f",
                    gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_LEFT]
                        .distance);
        ImGui::Text("right d = %.2f",
                    gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_RIGHT]
                        .distance);
        ImGui::Text(
            "left: n:(%.2f, %.3f, %.3f)\nright: n:(%.3f, %.3f, %.3f)",
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_LEFT].normal.x,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_LEFT].normal.y,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_LEFT].normal.z,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_RIGHT]
                .normal.x,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_RIGHT]
                .normal.y,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_RIGHT]
                .normal.z);

        ImGui::Text(
            "near: n:(%.2f, %.3f, %.3f)\nfar: n:(%.3f, %.3f, %.3f)",
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_NEAR].normal.x,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_NEAR].normal.y,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_NEAR].normal.z,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_FAR].normal.x,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_FAR].normal.y,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_FAR].normal.z);

        ImGui::Text(
            "bottom: n:(%.2f, %.3f, %.3f)\ntop: n:(%.3f, %.3f, %.3f)",
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_BOTTOM]
                .normal.x,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_BOTTOM]
                .normal.y,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_BOTTOM]
                .normal.z,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_TOP].normal.x,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_TOP].normal.y,
            gCoordinator.mCamera.frustum.planes[Frustum::FRUSTUM_TOP].normal.z);
        ImGui::End();

        if (cursorOn) {
            ImGui::Begin("Debug Menu");
            // if(DEBUG){
            // 	ImGui::DragInt("tps", &g.ticksPerSecond, 1, 0, 1000);
            // }
            // Text that appears in the window
            ImGui::Checkbox("generate chunks",
                            &gCoordinator.mChunkManager->genChunk);
            ImGui::LabelText("##moveSpeedLabel", "Movement Speed");
            ImGui::SliderFloat("##moveSpeedSlider",
                               &gCoordinator.mCamera.cameraSpeedMultiplier,
                               1.0f, 1000.0f);
            ImGui::LabelText("##chunkGenDistanceLabel", "Chunk Gen Distance");
            ImGui::SliderInt(
                "##chunkGenDistanceSlider",
                (int *)&(gCoordinator.mChunkManager->chunkGenDistance), 1, 16);
            ImGui::LabelText("##renderDistanceLabel", "Render Distance");
            ImGui::SliderInt(
                "##renderDistanceSlider",
                (int *)&(gCoordinator.mChunkManager->chunkRenderDistance), 1,
                16);
            ImGui::LabelText("##zFarLabel", "zFar");
            ImGui::SliderFloat("##zFarSlider", &gCoordinator.mCamera.zFar, 1.0f,
                               2000.0f);
            ImGui::LabelText("##fovSliderLabel", "FOV");
            ImGui::SliderFloat("##fovSlider", &gCoordinator.mCamera.fov, 25.0f,
                               105.0f);
            // Slider that appears in the window
            // Ends the window
            ImGui::End();
        }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Swap buffers and poll IO events
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // optional: de-allocate all resources once they've outlived their purpose:
    // ------------------------------------------------------------------------
    // glDeleteVertexArrays(1, &VAO);
    // glDeleteBuffers(1, &VBO);

    // glfw: terminate, clearing all previously allocated GLFW resources.
    // ------------------------------------------------------------------
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}

// process all input: query GLFW whether relevant keys are pressed/released this
// frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow *window, bool *cursorOn) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float cameraSpeed = static_cast<float>(
        gCoordinator.mCamera.cameraSpeedMultiplier * deltaTime);
    constexpr glm::vec3 up = glm::vec3(0.0, 1.0, 0.0);

    if (!noclip) {
        // walk mode: WASD drives the player's horizontal velocity along the
        // camera's facing direction flattened onto the ground plane
        auto &rigidBody = gCoordinator.GetComponent<RigidBody>(player);
        auto &collider = gCoordinator.GetComponent<BoxCollider>(player);

        glm::vec3 forward = gCoordinator.mCamera.cameraFront;
        forward.y = 0.0f;
        forward = glm::length(forward) > 1e-4f ? glm::normalize(forward)
                                               : glm::vec3(0.0f, 0.0f, -1.0f);
        glm::vec3 right = glm::normalize(glm::cross(forward, up));

        glm::vec3 wishDir(0.0f);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            wishDir += forward;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            wishDir -= forward;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            wishDir -= right;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            wishDir += right;
        if (glm::length(wishDir) > 1e-4f)
            wishDir = glm::normalize(wishDir) * WALK_SPEED;

        rigidBody.velocity.x = wishDir.x;
        rigidBody.velocity.z = wishDir.z;

        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS &&
            collider.onGround) {
            rigidBody.velocity.y = JUMP_SPEED;
            collider.onGround = false;
        }
    } else {
        // noclip mode: free-fly camera
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            gCoordinator.mCamera.cameraPos +=
                cameraSpeed * gCoordinator.mCamera.cameraFront;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            gCoordinator.mCamera.cameraPos -=
                cameraSpeed * gCoordinator.mCamera.cameraFront;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            gCoordinator.mCamera.cameraPos -=
                glm::normalize(glm::cross(gCoordinator.mCamera.cameraFront,
                                          gCoordinator.mCamera.cameraUp)) *
                cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            gCoordinator.mCamera.cameraPos +=
                glm::normalize(glm::cross(gCoordinator.mCamera.cameraFront,
                                          gCoordinator.mCamera.cameraUp)) *
                cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
            gCoordinator.mCamera.cameraPos += up * cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
            gCoordinator.mCamera.cameraPos -= up * cameraSpeed;
        }
    }

    // insert into key press map
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) {
        keyPressMap[GLFW_KEY_F] = true;
    }

    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_RELEASE &&
        keyPressMap[GLFW_KEY_F]) {
        noclip = !noclip;
        auto &rigidBody = gCoordinator.GetComponent<RigidBody>(player);
        rigidBody.kinematic = noclip;
        rigidBody.velocity = glm::vec3(0.0f);
        if (!noclip) {
            // drop the player from wherever the camera flew to
            gCoordinator.GetComponent<Transform>(player).position =
                gCoordinator.mCamera.cameraPos - PLAYER_EYE_OFFSET;
            gCoordinator.GetComponent<BoxCollider>(player).onGround = false;
        }
        keyPressMap[GLFW_KEY_F] = false;
    }

    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS) {
        keyPressMap[GLFW_KEY_B] = true;
    }

    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
        keyPressMap[GLFW_KEY_X] = true;
    }

    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_RELEASE &&
        keyPressMap[GLFW_KEY_B]) {
        *cursorOn = !(*cursorOn);
        glfwSetCursorPosCallback(window, *cursorOn ? imgui_mouse_callback
                                                   : mouse_callback);
        glfwSetScrollCallback(window, *cursorOn ? imgui_mouse_callback
                                                : scroll_callback);
        glfwSetInputMode(window, GLFW_CURSOR,
                         *cursorOn ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
        keyPressMap[GLFW_KEY_B] = false;
    }

    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_RELEASE &&
        keyPressMap[GLFW_KEY_X]) {
        gCoordinator.mChunkManager->genChunk =
            !gCoordinator.mChunkManager->genChunk;
        keyPressMap[GLFW_KEY_X] = false;
    }
}

// glfw: whenever the window size changed (by OS or user resize) this callback
// function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    // make sure the viewport matches the new window dimensions; note that width
    // and height will be significantly larger than specified on retina
    // displays.
    glViewport(0, 0, width, height);
}

// Function to calculate and return the FPS as a string
int calculateFPS(float deltaTime) {
    static int frameCount = 0;
    static float elapsedTime = 0.0f;
    static float lastTime = 0.0f;

    elapsedTime += deltaTime;
    frameCount++;

    if (elapsedTime - lastTime >= 1.0f) { // Update every second
        lastTime = elapsedTime;
        int fps = frameCount;
        frameCount = 0;
        return fps;
    }

    return -1;
}

// Function to calculate and return the RAM usage as a string
float calculateMemUsage() {
    float memUsage = (float)getMemoryUsage();
    return memUsage;
}

// glfw: whenever the mouse moves, this callback is called
// -------------------------------------------------------
void mouse_callback(GLFWwindow *window, double xposIn, double yposIn) {
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (gCoordinator.mCamera.firstMouse) {
        gCoordinator.mCamera.lastX = xpos;
        gCoordinator.mCamera.lastY = ypos;
        gCoordinator.mCamera.firstMouse = false;
    }

    float xoffset = xpos - gCoordinator.mCamera.lastX;
    float yoffset = gCoordinator.mCamera.lastY -
                    ypos; // reversed since y-coordinates go from bottom to top
    gCoordinator.mCamera.lastX = xpos;
    gCoordinator.mCamera.lastY = ypos;

    float sensitivity = 0.1f; // change this value to your liking
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    gCoordinator.mCamera.yaw += xoffset;
    gCoordinator.mCamera.pitch += yoffset;

    // make sure that when pitch is out of bounds, screen doesn't get
    // flipped
    if (gCoordinator.mCamera.pitch > 89.0f)
        gCoordinator.mCamera.pitch = 89.0f;
    if (gCoordinator.mCamera.pitch < -89.0f)
        gCoordinator.mCamera.pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(gCoordinator.mCamera.yaw)) *
              cos(glm::radians(gCoordinator.mCamera.pitch));
    front.y = sin(glm::radians(gCoordinator.mCamera.pitch));
    front.z = sin(glm::radians(gCoordinator.mCamera.yaw)) *
              cos(glm::radians(gCoordinator.mCamera.pitch));

    gCoordinator.mCamera.cameraFront = glm::normalize(front);

    // Calculate the right vector
    gCoordinator.mCamera.cameraRight = glm::normalize(glm::cross(
        gCoordinator.mCamera.cameraFront, glm::vec3(0.0f, 1.0f, 0.0f)));

    // Calculate the up vector
    gCoordinator.mCamera.cameraUp = glm::normalize(glm::cross(
        gCoordinator.mCamera.cameraRight, gCoordinator.mCamera.cameraFront));

    // Calculate the left vector (opposite of right)
    gCoordinator.mCamera.cameraLeft = -gCoordinator.mCamera.cameraRight;

    // The top vector is the same as the up vector in this case
    gCoordinator.mCamera.cameraTop = gCoordinator.mCamera.cameraUp;

    gCoordinator.mCamera.frustum =
        createFrustumFromCamera(gCoordinator.mCamera);
}

void imgui_mouse_callback(GLFWwindow *window, double xposIn, double yposIn) {
    ImGuiIO io = ImGui::GetIO();
    double cursorX, cursorY;
    glfwGetCursorPos(window, &cursorX, &cursorY);
    ImGui_ImplGlfw_CursorPosCallback(window, cursorX, cursorY);
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
    gCoordinator.mCamera.cameraSpeedMultiplier -= (float)yoffset;
    if (gCoordinator.mCamera.cameraSpeedMultiplier < 1.0f)
        gCoordinator.mCamera.cameraSpeedMultiplier = 1.0f;
    if (gCoordinator.mCamera.cameraSpeedMultiplier > 1000.0f)
        gCoordinator.mCamera.cameraSpeedMultiplier = 1000.0f;

    gCoordinator.mCamera.frustum =
        createFrustumFromCamera(gCoordinator.mCamera);
}



// functions for rendering blocks from demo
// -------------------------------------------------------------

void createMovingBlocksWave(ChunkMesh<float> * entityMesh, float deltaTime){
    static float time = 0.0f;
    time += deltaTime;

    
    // Create a 10x10 grid of blocks
    for (int x = 0; x < 30; x++) {
        for (int z = 0; z < 30; z++) {
            // Calculate position with spacing
            float blockX = x * 1.f; // Center the grid
            float blockZ = z * 1.f;
            
            // Create random phase offset for each block
            float phaseOffset = (x * 0.7f + z * 0.5f) * 3.14159f;
            
            // Calculate wave that starts from corner (0,0) and ripples to corner (9,9)
            float distanceFromCorner = (float)sqrt(x*x + z*z); // Distance from origin corner
            float waveSpeed = 2.0f;
            float waveFreq = 0.5f;
            float blockY = sin(time * waveSpeed + distanceFromCorner * waveFreq) * 2.0f;
            
            // Random color for each block based on x/z
            float r = 0.1f; // Keep red low for blue/green gradient
            float g = 0.3f + (static_cast<float>(x) / 25.0f) * 0.6f; // Green gradient across X
            float b = 0.3f + (static_cast<float>(z) / 25.0f) * 0.6f; // Blue gradient across Z
            
            Block::creatColourCube(glm::vec3(blockX, blockY, blockZ),
                                   glm::vec3(2.0f, 2.0f, 2.0f),
                                   glm::vec3(r, g, b),
                                   entityMesh->vertices,
                                   entityMesh->indices,
                                   &(entityMesh->vertexCount),
                                   &(entityMesh->triangleCount));
        }
    }
}

void createMovingBlocksRandom(ChunkMesh<float> * entityMesh, float deltaTime){
    static float time = 0.0f;
    time += deltaTime;

    
    // Create a 30x30 grid of blocks
    for (int x = 0; x < 30; x++) {
        for (int z = 0; z < 30; z++) {
            // Calculate position with spacing
            float blockX = x * 1.f; // Center the grid
            float blockZ = z * 1.f;
            
            // Create random phase offset for each block
            float phaseOffset = (x * 0.7f + z * 0.5f) * 3.14159f;
            
            // Calculate sine wave height with random variations
            float angle = (x + z) * 0.1f;
            float waveHeight = sin(time * 2.0f + phaseOffset) * 2.0f;
            float randomOffset = sin(time * 1.3f + phaseOffset * 2.0f) * 0.5f;
            float blockY = waveHeight + randomOffset - angle;
            
            // Random color for each block based on x/z
            float r = 0.1f; // Keep red low for blue/green gradient
            float g = 0.3f + (static_cast<float>(x) / 29.0f) * 0.6f; // Green gradient across X
            float b = 0.3f + (static_cast<float>(z) / 29.0f) * 0.6f; // Blue gradient across Z
            
            Block::creatColourCube(glm::vec3(blockX, blockY + 10, blockZ),
                                   glm::vec3(1.0f, 1.0f, 1.0f),
                                   glm::vec3(r, g, b),
                                   entityMesh->vertices,
                                   entityMesh->indices,
                                   &(entityMesh->vertexCount),
                                   &(entityMesh->triangleCount));
        }
    }
}
