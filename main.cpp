#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp> //core glm functionality
#include <glm/gtc/matrix_transform.hpp> //glm extension for generating common transformation matrices
#include <glm/gtc/matrix_inverse.hpp> //glm extension for computing inverse matrices
#include <glm/gtc/type_ptr.hpp> //glm extension for accessing the internal data structure of glm types

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"
#include "Rain.hpp"
#include "SkyBox.hpp"

#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

// window
gps::Window myWindow;

// matrices
glm::mat4 view;
glm::mat4 projection;

// shaders
gps::Shader myBasicShader; // object shader
gps::Shader depthMapShader; // shadow shader
gps::Shader skyboxShader; // skybox shader

// 3D Models
gps::Model3D city_scene;
gps::Model3D metroTrain;
gps::Model3D waterBottle;
gps::SkyBox mySkyBox;
gps::Rain myRain(3000);

double lastTime = 0.0;

// render modes
bool isFlat = false;	// low poly
bool noTexture = false; // solid no texture

// shadow
GLuint shadowMapFBO = 0;
GLuint depthMapTexture = 0;
const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
glm::mat4 cachedLightSpaceTrMatrix = glm::mat4(1.0f);

// shader uniform locations
GLint modelLoc = -1;
GLint viewLoc = -1;
GLint projectionLoc = -1;
GLint normalMatrixLoc = -1;
GLint lightDirLoc = -1;
GLint lightColorLoc = -1;
GLint isFlatLoc = -1;
GLint noTextureLoc = -1;
GLint alphaOverrideLoc = -1;
GLint cameraPosLoc = -1;
GLint lightSpaceTrMatrixLoc = -1;
GLint shadowMapLoc = -1;
GLint isTrainLoc = -1;
GLint isBottleLoc = -1;

// skybox shader uniform locations
GLint skyboxDayFactorLoc = -1;
GLint skyboxFogEnabledLoc = -1;
GLint skyboxFogColorLoc = -1;

GLenum glCheckError_(const char *file, int line) {
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR) {
		std::string error;
		switch (errorCode) {
			case GL_INVALID_ENUM:
				error = "INVALID_ENUM";
				break;
			case GL_INVALID_VALUE:
				error = "INVALID_VALUE";
				break;
			case GL_INVALID_OPERATION:
				error = "INVALID_OPERATION";
				break;
			case GL_OUT_OF_MEMORY:
				error = "OUT_OF_MEMORY";
				break;
			case GL_INVALID_FRAMEBUFFER_OPERATION:
				error = "INVALID_FRAMEBUFFER_OPERATION";
				break;
		}
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// camera
gps::Camera myCamera(
	glm::vec3(0.0f, 1.95f, 4.0f),
	glm::vec3(0.0f, 1.95f, -10.0f),
	glm::vec3(0.0f, 1.0f, 0.0f));

GLfloat cameraSpeed = 0.05f;
GLfloat yaw = -90.0f;
GLfloat pitch = 0.0f;

bool firstMouse = true; // setting the cursor in the middle of the window
float lastX = 400.0f;
float lastY = 300.0f;
bool cameraFreeze = false; // freezes the camera for cursor control
bool walkMode = true; //start in walk mode
float floorY = 0.0f;
float eyeHeight = 1.6f;


// collisions
struct BoundingBox {
	float minX, maxX;
	float minY, maxY;
	float minZ, maxZ;
};

float streetY =  0.25f; // street Y
float platformY = -1.61f; // platform between the first and second flight of stairs
float metroY = -3.76f; // metro station Y
// used for calculating the incline when walking down the staris
float stairsMinX = 13.0f;
float stairsMaxX = 17.5f;
float stairs1StartZ =  9.18f;
float stairs1EndZ = 13.25f;
float stairs2StartZ = 17.30f;
float stairs2EndZ = 29.55f;

std::vector<BoundingBox> obstacleBoxes = {
	// street floor
	{ -6.50f, 20.50f, -1.00f, -0.11f,  -6.50f,   9.00f },
	// street level walls
	{ -6.00f,  2.50f, -0.50f,  6.50f,  -6.50f,   3.20f },
	{ -6.50f, -5.50f, -0.50f,  6.50f,  -6.50f,   7.00f },
	{ -6.50f,  2.20f, -0.50f,  6.50f,   6.50f,   7.20f },
	{  2.50f, 17.50f, -0.50f,  7.00f,   0.80f,   3.55f },
	{  2.00f, 13.50f, -0.50f,  7.00f,   6.20f,   9.60f },
	{ 17.20f, 20.50f, -0.50f,  8.50f,   3.00f,   9.60f },

	// metro entrance
	{ 13.45f, 13.70f, -3.95f,  2.65f,   8.95f,  29.50f },
	{ 17.10f, 17.35f, -3.95f,  2.65f,   8.80f,  29.50f },
	{ 13.45f, 17.35f,  2.45f,  2.70f,   8.80f,  12.95f },
	{ 13.45f, 17.35f,  1.15f,  1.55f,  12.95f,  29.55f },

	// first flight of stairs
	{ 13.50f, 17.30f, -2.50f, -0.45f,   9.00f,  10.00f },
	{ 13.50f, 17.30f, -2.50f, -0.85f,  10.00f,  11.00f },
	{ 13.50f, 17.30f, -2.50f, -1.30f,  11.00f,  12.00f },
	{ 13.50f, 17.30f, -2.50f, -1.75f,  12.00f,  13.00f },

	// intermediate stairs floor
	{ 13.50f, 17.30f, -2.50f, -1.80f,  13.00f,  17.40f },

	// second flight of stairs
	{ 13.50f, 17.30f, -4.50f, -2.15f,  17.40f,  19.40f },
	{ 13.50f, 17.30f, -4.50f, -2.50f,  19.40f,  21.40f },
	{ 13.50f, 17.30f, -4.50f, -2.85f,  21.40f,  23.40f },
	{ 13.50f, 17.30f, -4.50f, -3.20f,  23.40f,  25.40f },
	{ 13.50f, 17.30f, -4.50f, -3.55f,  25.40f,  27.40f },
	{ 13.50f, 17.30f, -4.50f, -3.91f,  27.40f,  29.40f },

	// metro under stairs
	{ 11.80f, 20.40f, -4.50f, -3.91f,  12.70f,  36.10f },
	{ 11.80f, 13.50f, -0.85f, -0.45f,  12.70f,  29.55f },
	{ 17.30f, 20.40f, -0.85f, -0.45f,  12.70f,  29.55f },
	{ 11.80f, 20.40f, -0.85f, -0.45f,  29.55f,  36.10f },
	{ 20.10f, 20.45f, -4.50f, -0.45f,  12.66f,  36.32f },
	{ 11.80f, 13.50f, -4.50f, -0.45f,  12.66f,  12.95f },
	{ 17.30f, 20.45f, -4.50f, -0.45f,  12.66f,  12.95f },
	{ 17.25f, 20.45f, -4.50f, -0.45f,  35.80f,  36.15f },

	// inside metro
	{ 11.80f, 17.45f, -5.10f, -3.91f,  35.80f, 132.25f }, // metro floor
	{  8.00f, 17.85f, -0.80f, -0.45f,  35.80f, 132.25f }, // metro ceiling
	{ 17.22f, 17.50f, -4.50f, -0.45f,  35.80f, 132.25f }, // right wall
	{ 11.80f, 17.95f, -4.50f, -0.45f, 131.70f, 132.30f }, // far end wall
	{ 11.40f, 11.84f, -5.50f, -0.45f,  12.66f, 132.30f }, // track limit

	// metro columns
	{ 12.19f, 12.71f, -3.92f, -0.85f,  14.37f,  14.87f },
	{ 12.19f, 12.71f, -3.92f, -0.85f,  19.37f,  19.87f },
	{ 12.19f, 12.71f, -3.92f, -0.85f,  24.37f,  24.87f },
	{ 12.19f, 12.71f, -3.92f, -0.85f,  29.37f,  29.87f },
	{ 12.19f, 12.71f, -3.92f, -0.85f,  34.37f,  34.87f },

	{ 18.93f, 19.45f, -3.92f, -0.85f,  14.37f,  14.87f },
	{ 18.93f, 19.45f, -3.92f, -0.85f,  19.37f,  19.87f },
	{ 18.93f, 19.45f, -3.92f, -0.85f,  24.37f,  24.87f },
	{ 18.93f, 19.45f, -3.92f, -0.85f,  29.37f,  29.87f },
	{ 18.93f, 19.45f, -3.92f, -0.85f,  34.37f,  34.87f },

	{ 16.40f, 16.69f, -3.92f, -0.80f,  38.53f,  38.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  43.53f,  43.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  48.53f,  48.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  53.53f,  53.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  58.53f,  58.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  63.53f,  63.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  68.53f,  68.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  73.53f,  73.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  78.53f,  78.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  83.53f,  83.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  88.53f,  88.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  93.53f,  93.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f,  98.53f,  98.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f, 103.53f, 103.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f, 108.53f, 108.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f, 113.53f, 113.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f, 118.53f, 118.88f },
	{ 16.40f, 16.69f, -3.92f, -0.80f, 123.53f, 123.89f },
	{ 16.40f, 16.69f, -3.92f, -0.80f, 128.54f, 128.88f }
};

// check the AABB collision
bool boxIntersect(const BoundingBox& a, const BoundingBox& b) {
	return (a.minX <= b.maxX && a.maxX >= b.minX) &&
		   (a.minY <= b.maxY && a.maxY >= b.minY) &&
		   (a.minZ <= b.maxZ && a.maxZ >= b.minZ);
}

// creates an AABB box around the camera
BoundingBox getCameraBox(glm::vec3 cameraPosition) {
	float width  = 0.4f; // offset x
	float height = 1.5f; // offset y
	float above  = 0.2f; // offset z
	return {
		cameraPosition.x - width, cameraPosition.x + width,
		cameraPosition.y - height, cameraPosition.y + above,
		cameraPosition.z - width, cameraPosition.z + width
	};
}

// checks for the collision with the objects from the scene
bool hitObstacle(glm::vec3 cameraPosition) {
	BoundingBox camBox = getCameraBox(cameraPosition);
	for (const BoundingBox& wall : obstacleBoxes) {
		if (boxIntersect(camBox, wall)) {
			return true;
		}
	}
	return false;
}

// calculate the Y for the floor - used in walk mode not to clip through the map
float getFloorHeight(glm::vec3 pos) {
	bool inStairsX = (pos.x >= stairsMinX && pos.x <= stairsMaxX);

	if (inStairsX) {
		// first flight of stairs
		if (pos.z >= stairs1StartZ && pos.z <= stairs1EndZ) {
			float t = (pos.z - stairs1StartZ) / (stairs1EndZ - stairs1StartZ);
			return glm::mix(streetY, platformY, glm::clamp(t, 0.0f, 1.0f));
		}

		// horizontal floor between the stairs
		if (pos.z > stairs1EndZ && pos.z <= stairs2StartZ) {
			return platformY;
		}

		// second flight of stairs
		if (pos.z > stairs2StartZ && pos.z <= stairs2EndZ) {
			float t = (pos.z - stairs2StartZ) / (stairs2EndZ - stairs2StartZ);
			return glm::mix(platformY, metroY, glm::clamp(t, 0.0f, 1.0f));
		}
	}

	// checks for street or metro level
	float midY = (streetY + metroY) * 0.5f + eyeHeight;
	if (pos.y < midY) {
		return metroY;
	}
	return streetY;
}

// calculates the floor y - used in walk mode for stairs collision
float getGroundSurfaceY(glm::vec3 pos) {
	bool inStairsX = (pos.x >= 13.0f && pos.x <= 17.5f);
	if (inStairsX) {
		if (pos.z >= 9.0f && pos.z <= 13.0f) {
			float t = (pos.z - 9.0f) / (13.0f - 9.0f);
			return glm::mix(-0.11f, -1.80f, glm::clamp(t, 0.0f, 1.0f));
		}
		if (pos.z > 13.0f && pos.z <= 17.4f) {
			return -1.80f;
		}
		if (pos.z > 17.4f && pos.z <= 29.4f) {
			float t = (pos.z - 17.4f) / (29.4f - 17.4f);
			return glm::mix(-1.80f, -3.91f, glm::clamp(t, 0.0f, 1.0f));
		}
	}
	if (pos.y < -0.5f && pos.z >= 12.7f) {
		return -3.91f;
	}
	return -0.11f;
}


// metro train animation
enum TrainState {
	TRAIN_PARKED,
	TRAIN_DEPARTING, // +Z
	TRAIN_AWAY,      //
	TRAIN_ARRIVING   // -Z
};

glm::vec3 trainPos = glm::vec3(0.0f, 0.0f, 0.0f);
GLfloat trainSpeed = 0.1f;

TrainState trainState = TRAIN_PARKED;
float trainCurrentSpeed = 0.0f;
float trainCooldownTimer = 0.0f;
const float TRAIN_MAX_SPEED = 24.0f;
const float TRAIN_ACC = 7.0f;
const float TRAIN_DEC = 5.5f;
const float TRAIN_DEPART_END_Z = 102.0f;
const float TRAIN_ARRIVE_START_Z = -106.0f;
const float TRAIN_COOLDOWN = 3.0f;

// train fsm
void updateTrain(float deltaTime) {
	deltaTime = std::min(deltaTime, 0.1f);

	if (trainCooldownTimer > 0.0f) {
		trainCooldownTimer = std::max(0.0f, trainCooldownTimer - deltaTime);
	}

	if (trainState == TRAIN_DEPARTING) {
		trainCurrentSpeed = std::min(trainCurrentSpeed + TRAIN_ACC * deltaTime, TRAIN_MAX_SPEED);
		trainPos.z += trainCurrentSpeed * deltaTime;

		if (trainPos.z >= TRAIN_DEPART_END_Z) {
			trainPos.z = TRAIN_ARRIVE_START_Z;
			trainCurrentSpeed = 0.0f;
			trainState = TRAIN_AWAY;
			trainCooldownTimer = TRAIN_COOLDOWN;
		}
	} else if (trainState == TRAIN_ARRIVING) {
		float remaining = 0.0f - trainPos.z;
		if (remaining <= 0.05f) {
			trainPos.z = 0.0f;
			trainCurrentSpeed = 0.0f;
			trainState = TRAIN_PARKED;
			trainCooldownTimer = TRAIN_COOLDOWN;
		} else {
			float brakeSpeed = std::sqrt(2.0f * TRAIN_DEC * remaining);
			float desiredSpeed = std::min(TRAIN_MAX_SPEED, brakeSpeed);
			if (trainCurrentSpeed < desiredSpeed) {
				trainCurrentSpeed = std::min(trainCurrentSpeed + TRAIN_ACC * deltaTime, desiredSpeed);
			} else {
				trainCurrentSpeed = desiredSpeed;
			}
			trainPos.z += trainCurrentSpeed * deltaTime;
			if (trainPos.z > 0.0f) {
				trainPos.z = 0.0f;
			}
		}
	}
}

// water bottle
enum BottleState {
	BOTTLE_NONE,
	BOTTLE_FALLING,
	BOTTLE_ON_GROUND,
	BOTTLE_HELD
};

BottleState bottleState = BOTTLE_NONE;
glm::vec3 bottlePos = glm::vec3(2.93f, 0.48f, 6.30f);
glm::vec3 bottleVel = glm::vec3(0.0f);
float bottleRotY = 0.0f;
float bottleRotX = 0.0f;
float bottleScale = 1.0f;

const glm::vec3 VENDING_BLUE_POS = glm::vec3(2.93f, 1.05f, 6.42f);
const glm::vec3 VENDING_DISPENSER_POS = glm::vec3(2.93f, 0.48f, 6.15f);
const float BOTTLE_HALF_HEIGHT = 0.1483f;
const float BOTTLE_GRAVITY = -9.8f;
const float BOTTLE_MIN_SCALE = 0.4f;
const float BOTTLE_MAX_SCALE = 3.0f;

// check if i am close to the blue vending machine and looking at it
bool isLookingAtBlueVending() {
	glm::vec3 camPos = myCamera.getPosition();
	if (camPos.z >= 6.45f) {
		return false;
	}
	glm::vec3 toVending = VENDING_BLUE_POS - camPos;
	float dist = glm::length(toVending);
	if (dist > 4.5f || dist < 0.001f) {
		return false;
	}
	float alignment = glm::dot(myCamera.getFrontDirection(), toVending / dist);
	return alignment >= 0.72f;
}

// check if i am looking at the botle when it on the ground
bool isLookingAtBottle() {
	if (bottleState != BOTTLE_ON_GROUND) {
		return false;
	}
	glm::vec3 camPos = myCamera.getPosition();
	glm::vec3 bottleCenter = bottlePos + glm::vec3(0.0f, BOTTLE_HALF_HEIGHT * bottleScale, 0.0f);
	glm::vec3 toBottle = bottleCenter - camPos;
	float dist = glm::length(toBottle);
	if (dist > 3.5f || dist < 0.001f) {
		return false;
	}
	float alignment = glm::dot(myCamera.getFrontDirection(), toBottle / dist);
	return alignment >= 0.55f;
}

// bottle falling animation - changes y in a linear way
void updateBottle(float deltaTime) {
	deltaTime = std::min(deltaTime, 0.1f);

	if (bottleState == BOTTLE_FALLING) {
		bottleVel.y += BOTTLE_GRAVITY * deltaTime;
		bottlePos.y += bottleVel.y * deltaTime;

		float groundY = getGroundSurfaceY(bottlePos);
		if (bottlePos.y <= groundY) {
			bottlePos.y = groundY;
			bottleVel = glm::vec3(0.0f);
			bottleState = BOTTLE_ON_GROUND;
		}
	} else if (bottleState == BOTTLE_HELD) {
		glm::vec3 camPos = myCamera.getPosition();
		glm::vec3 front = myCamera.getFrontDirection();
		glm::vec3 right = myCamera.getRightDirection();
		glm::vec3 up = myCamera.getUpDirection();

		float holdDist   = 0.72f + (bottleScale - 1.0f) * 0.24f;
		float downOffset = 0.14f + BOTTLE_HALF_HEIGHT * bottleScale;
		bottlePos = camPos + front * holdDist + right * 0.20f - up * downOffset;
	}
}

// camera presentation animation
struct CameraKeyframe {
	glm::vec3 position;
	glm::vec3 target;
	float duration;
};

bool presentationActive = false;
int presentationSegment = 0;
float presentationTime = 0.0f;
bool presentationDepartureTrain = false;
bool presentationArrivalTrain = false;

std::vector<CameraKeyframe> presentationFrames = {
	// 0 front of the retsaurant
	{ glm::vec3(-3.0f,  2.4f,  5.3f), glm::vec3( 4.0f,  2.5f,  4.8f), 4.0f },
	// 1 vending machine
	{ glm::vec3( 2.2f,  2.1f,  4.9f), glm::vec3( 9.5f,  2.8f,  4.8f), 4.5f },
	// 2 neon signs
	{ glm::vec3( 9.5f,  2.2f,  4.9f), glm::vec3(15.2f,  2.6f,  5.5f), 4.0f },
	// 3 street corner
	{ glm::vec3(12.6f,  2.2f,  4.0f), glm::vec3(13.6f,  2.0f,  5.0f), 3.0f },
	// 4 metro entrance top of stairs
	{ glm::vec3(15.7f,  1.6f,  5.8f), glm::vec3(15.4f, -2.0f, 29.5f), 4.5f },
	// 5 going down the stairs
	{ glm::vec3(15.4f,  0.0f, 17.4f), glm::vec3(15.4f, -2.0f, 29.5f), 4.5f },
	// 6 end of the stairs
	{ glm::vec3(15.4f, metroY + eyeHeight, 29.6f), glm::vec3(15.0f, -2.1f, 40.0f), 3.5f },
	// 7 train leaving
	{ glm::vec3(14.8f, metroY + eyeHeight, 38.0f), glm::vec3(12.2f, -2.1f, 55.0f), 4.5f },
	// 8 watching the train
	{ glm::vec3(14.5f, metroY + eyeHeight, 54.0f), glm::vec3(11.8f, -2.1f, 70.0f), 3.0f },
	// 9 train gone
	{ glm::vec3(14.5f, metroY + eyeHeight, 62.0f), glm::vec3(11.5f, -2.1f, 82.0f), 4.0f },
	// 10 turning back to see the train arriving
	{ glm::vec3(14.5f, metroY + eyeHeight, 71.0f), glm::vec3(12.5f, -2.2f, 64.0f), 5.0f },
	// 11 final frame
	{ glm::vec3(14.5f, metroY + eyeHeight, 77.0f), glm::vec3(13.5f, -2.0f, 70.0f), 0.0f }
};

// sets the camera to look at the specified target
void setCameraLookAt(const glm::vec3& pos, const glm::vec3& target) {
	glm::vec3 dir = target - pos;
	if (glm::length(dir) < 0.0001f) {
		dir = glm::vec3(0.0f, 0.0f, -1.0f);
	} else {
		dir = glm::normalize(dir);
	}

	pitch = glm::clamp(glm::degrees(std::asin(glm::clamp(dir.y, -1.0f, 1.0f))), -89.0f, 89.0f);
	yaw   = glm::degrees(std::atan2(dir.z, dir.x));

	myCamera.setPosition(pos);
	myCamera.rotate(pitch, yaw);
}

// runs the camera presentation
void updatePresentation(float deltaTime) {
	if (!presentationActive || presentationFrames.size() < 2) {
		return;
	}

	deltaTime = std::min(deltaTime, 0.1f);
	presentationTime += deltaTime;

	while (presentationSegment + 1 < (int)presentationFrames.size() &&
		   presentationTime >= presentationFrames[presentationSegment].duration) {
		presentationTime -= presentationFrames[presentationSegment].duration;
		presentationSegment++;

		// frame 7 - train departure
		if (presentationSegment == 7 && !presentationDepartureTrain && trainCooldownTimer <= 0.0f) {
			presentationDepartureTrain = true;
			if (trainState == TRAIN_PARKED) {
				trainState = TRAIN_DEPARTING;
				trainCurrentSpeed = 0.0f;
			} else if (trainState == TRAIN_AWAY) {
				trainState = TRAIN_ARRIVING;
				trainCurrentSpeed = TRAIN_MAX_SPEED;
			}
		}
	}

	// frame 10 - train arrival
	if (presentationSegment == 10 && !presentationArrivalTrain && trainCooldownTimer <= 0.0f) {
		if (trainState == TRAIN_AWAY) {
			presentationArrivalTrain = true;
			trainState = TRAIN_ARRIVING;
			trainCurrentSpeed = TRAIN_MAX_SPEED;
		} else if (trainState == TRAIN_PARKED) {
			presentationArrivalTrain = true;
			trainState = TRAIN_DEPARTING;
			trainCurrentSpeed = 0.0f;
		}
	}

	if (presentationSegment + 1 >= (int)presentationFrames.size()) {
		const CameraKeyframe& lastFrame = presentationFrames.back();
		setCameraLookAt(lastFrame.position, lastFrame.target);
		presentationActive = false;
		firstMouse = true;
		return;
	}

	const CameraKeyframe& a = presentationFrames[presentationSegment];
	const CameraKeyframe& b = presentationFrames[presentationSegment + 1];
	float duration = std::max(a.duration, 0.001f);
	float t = glm::clamp(presentationTime / duration, 0.0f, 1.0f);
	float s = t * t * (3.0f - 2.0f * t); // smoothstep between frames

	glm::vec3 pos = glm::mix(a.position, b.position, s);
	glm::vec3 target = glm::mix(a.target, b.target, s);
	setCameraLookAt(pos, target);
}

//lights

// global lightning
glm::vec3 lightDir;
glm::vec3 lightColor;

// day/night switch
bool isDay = false;
float dayFactor = 0.0f; // 0.0 - night, 1.0 - day
float targetDayFactor = 0.0f;
const float DAY_NIGHT_SPEED = 0.55f;

// fog
bool fogEnabled = false;
GLint fogEnabledLoc = -1;
GLint fogColorLoc = -1;

// spot light
bool flashlightOn = false;
GLint flashlightOnLoc = -1;

// point lights
struct PointLight {
	glm::vec3 position;
	glm::vec3 color;
	float constant;
	float linear;
	float quadratic;
	bool isMetroLight = false;
	bool attachedToTrain = false;
};

struct PointLightUniformLocs {
	GLint position;
	GLint color;
	GLint constant;
	GLint linear;
	GLint quadratic;
};

const int MAX_SHADER_POINT_LIGHTS = 64;
GLint numPointLightsLoc = -1;
PointLightUniformLocs pointLightLocs[MAX_SHADER_POINT_LIGHTS];

std::vector<PointLight> pointLights = {
	// restaurant sign
	{ glm::vec3(-0.57f, 1.90f, 2.85f), glm::vec3(1.80f, 0.85f, 0.25f), 1.0f, 0.22f, 0.20f },

	// restaurant wall (right & left)
	{ glm::vec3(-3.23f, 3.75f, 3.61f), glm::vec3(1.80f, 1.35f, 0.55f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3(-4.13f, 3.74f, 3.60f), glm::vec3(1.80f, 1.35f, 0.55f), 1.0f, 0.22f, 0.20f },

	// white light sign right
	{ glm::vec3(5.04f, 4.21f, 5.79f), glm::vec3(0.75f, 0.75f, 0.75f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3(5.54f, 4.21f, 5.79f), glm::vec3(0.75f, 0.75f, 0.75f), 1.0f, 0.22f, 0.20f },

	// dark blue sign - left
	{ glm::vec3( 5.30f, 3.36f, 3.98f), glm::vec3(0.05f, 0.25f, 2.50f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3( 5.77f, 3.39f, 3.98f), glm::vec3(0.05f, 0.25f, 2.50f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3( 5.68f, 3.97f, 3.98f), glm::vec3(0.05f, 0.25f, 2.50f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3( 5.20f, 3.84f, 3.98f), glm::vec3(0.05f, 0.25f, 2.50f), 1.0f, 0.22f, 0.20f },

	// round blue sign
	{ glm::vec3(11.30f, 2.58f, 5.80f), glm::vec3(0.15f, 0.95f, 2.50f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3(10.65f, 2.56f, 5.80f), glm::vec3(0.15f, 0.95f, 2.50f), 1.0f, 0.22f, 0.20f },

	// hot pink neon sign
	{ glm::vec3(12.61f, 2.89f, 3.95f), glm::vec3(2.00f, 0.08f, 1.65f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3(12.58f, 3.95f, 3.95f), glm::vec3(2.00f, 0.08f, 1.65f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3(13.07f, 2.89f, 3.95f), glm::vec3(2.00f, 0.08f, 1.65f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3(13.07f, 3.95f, 3.95f), glm::vec3(2.00f, 0.08f, 1.65f), 1.0f, 0.22f, 0.20f },

	// red sign - right
	{ glm::vec3( 8.10f, 3.43f, 5.79f), glm::vec3(3.00f, 0.19f, 0.19f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3( 8.62f, 3.43f, 5.79f), glm::vec3(3.00f, 0.19f, 0.19f), 1.0f, 0.22f, 0.20f },

	// orange sign
	{ glm::vec3( 8.01f, 3.46f, 3.96f), glm::vec3(2.40f, 1.05f, 0.15f), 1.0f, 0.22f, 0.20f },
	{ glm::vec3( 8.83f, 3.35f, 4.01f), glm::vec3(2.40f, 1.05f, 0.15f), 1.0f, 0.22f, 0.20f },

	// Snack alb/galben
	{ glm::vec3(13.06f, 4.94f, 5.80f), glm::vec3(2.20f, 1.40f, 0.15f), 1.0f, 0.22f, 0.20f },

	// near metro street light
	{ glm::vec3(15.83f, 4.07f, 5.30f), glm::vec3(1.90f, 1.05f, 0.30f), 1.0f, 0.22f, 0.20f },

	// street lantern
	{ glm::vec3(5.03f, 3.12f, 5.07f), glm::vec3(1.35f, 1.35f, 1.35f), 1.0f, 0.22f, 0.20f },

	// jazz sign
	{ glm::vec3(15.25f, 1.40f, 3.95f), glm::vec3(2.40f, 1.75f, 0.20f), 1.0f, 0.22f, 0.20f },


	// metro stairs
	{ glm::vec3(15.40f,  2.00f,  10.50f), glm::vec3(0.45f, 0.65f, 0.55f), 1.0f, 0.35f, 0.44f, true }, // Intrare scara 1 (fluorescent rece)
	{ glm::vec3(15.40f,  0.85f,  15.20f), glm::vec3(0.40f, 0.70f, 0.42f), 1.0f, 0.35f, 0.44f, true }, // Platforma intermediara
	{ glm::vec3(15.40f,  0.70f,  23.50f), glm::vec3(1.10f, 0.12f, 0.08f), 1.0f, 0.35f, 0.44f, true }, // Scara 2 (lumina rosie de avarie)

	// Hol statie metrou (Concourse)
	{ glm::vec3(15.40f, -1.10f,  32.00f), glm::vec3(0.42f, 0.68f, 0.45f), 1.0f, 0.22f, 0.20f, true }, // Hol central (verde-fluorescent)
	{ glm::vec3(18.50f, -1.10f,  22.00f), glm::vec3(0.25f, 0.40f, 0.38f), 1.0f, 0.35f, 0.44f, true }, // Hol lateral dreapta (rece)

	// metro light - with dark spots in between
	{ glm::vec3(14.50f, -1.05f,  42.00f), glm::vec3(0.38f, 0.62f, 0.45f), 1.0f, 0.22f, 0.20f, true }, // Peron inceput
	{ glm::vec3(14.50f, -1.05f,  60.00f), glm::vec3(0.45f, 0.70f, 0.48f), 1.0f, 0.22f, 0.20f, true }, // Peron zona 2
	{ glm::vec3(14.50f, -1.05f,  78.00f), glm::vec3(0.30f, 0.50f, 0.42f), 1.0f, 0.22f, 0.20f, true }, // Peron zona 3
	{ glm::vec3(14.50f, -1.05f,  96.00f), glm::vec3(0.40f, 0.65f, 0.42f), 1.0f, 0.22f, 0.20f, true }, // Peron zona 4
	{ glm::vec3(14.50f, -1.05f, 114.00f), glm::vec3(0.30f, 0.45f, 0.42f), 1.0f, 0.22f, 0.20f, true }, // Peron zona 5
	{ glm::vec3(14.50f, -1.10f, 129.00f), glm::vec3(1.30f, 0.08f, 0.06f), 1.0f, 0.22f, 0.20f, true }, // Capat peron (rosu de avarie)

	// train lights
	{ glm::vec3(12.15f, -2.20f,  44.00f), glm::vec3(1.65f, 1.15f, 0.35f), 1.0f, 0.35f, 0.44f, true, true },
	{ glm::vec3(12.15f, -2.20f,  57.00f), glm::vec3(1.65f, 1.15f, 0.35f), 1.0f, 0.35f, 0.44f, true, true },
	{ glm::vec3(12.15f, -2.20f,  70.00f), glm::vec3(1.65f, 1.15f, 0.35f), 1.0f, 0.35f, 0.44f, true, true },
	{ glm::vec3(12.15f, -2.20f,  83.00f), glm::vec3(1.65f, 1.15f, 0.35f), 1.0f, 0.35f, 0.44f, true, true },
	{ glm::vec3(12.15f, -2.20f,  96.00f), glm::vec3(1.65f, 1.15f, 0.35f), 1.0f, 0.35f, 0.44f, true, true },
	{ glm::vec3(12.15f, -2.20f, 109.00f), glm::vec3(1.65f, 1.15f, 0.35f), 1.0f, 0.35f, 0.44f, true, true },
	{ glm::vec3(12.15f, -2.20f, 122.00f), glm::vec3(1.65f, 1.15f, 0.35f), 1.0f, 0.35f, 0.44f, true, true }
};

// calculates fog based of time of day
glm::vec3 computeFogColor(float t, float twilight) {
	glm::vec3 nightFog(0.07f, 0.095f, 0.14f);
	glm::vec3 dayFog(0.55f, 0.62f, 0.68f);
	glm::vec3 duskFog(0.14f, 0.06f, 0.02f);
	return glm::mix(nightFog, dayFog, t) + duskFog * twilight;
}

// day - night transition
void updateDayNight(float deltaTime) {
	deltaTime = std::min(deltaTime, 0.1f);
	if (std::abs(dayFactor - targetDayFactor) <= 0.0001f) {
		return;
	}

	if (dayFactor < targetDayFactor) {
		dayFactor = std::min(targetDayFactor, dayFactor + DAY_NIGHT_SPEED * deltaTime);
	} else {
		dayFactor = std::max(targetDayFactor, dayFactor - DAY_NIGHT_SPEED * deltaTime);
	}

	float t = dayFactor * dayFactor * (3.0f - 2.0f * dayFactor); // smoothstep
	float twilight = std::sin(t * 3.1415f);

	glm::vec3 nightLight(0.12f, 0.16f, 0.28f);
	glm::vec3 dayLight(0.95f, 0.92f, 0.85f);
	glm::vec3 duskAccent(0.18f, 0.06f, -0.04f);
	lightColor = glm::mix(nightLight, dayLight, t) + duskAccent * twilight;

	glm::vec3 fogCol = computeFogColor(t, twilight);
	glm::vec3 clearCol = fogEnabled ? fogCol : glm::mix(glm::vec3(0.02f, 0.03f, 0.06f), glm::vec3(0.53f, 0.72f, 0.92f), t);
	glClearColor(clearCol.r, clearCol.g, clearCol.b, 1.0f);

	myBasicShader.useShaderProgram();
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));
	glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogCol));

	skyboxShader.useShaderProgram();
	glUniform1f(skyboxDayFactorLoc, dayFactor);
	glUniform3fv(skyboxFogColorLoc, 1, glm::value_ptr(fogCol));
}

// loads the uniform light locations once
void cachePointLightUniforms(gps::Shader& shader) {
	shader.useShaderProgram();
	numPointLightsLoc = glGetUniformLocation(shader.shaderProgram, "numPointLights");
	for (int i = 0; i < MAX_SHADER_POINT_LIGHTS; i++) {
		std::string prefix = "pointLights[" + std::to_string(i) + "].";
		pointLightLocs[i].position  = glGetUniformLocation(shader.shaderProgram, (prefix + "position").c_str());
		pointLightLocs[i].color     = glGetUniformLocation(shader.shaderProgram, (prefix + "color").c_str());
		pointLightLocs[i].constant  = glGetUniformLocation(shader.shaderProgram, (prefix + "constant").c_str());
		pointLightLocs[i].linear    = glGetUniformLocation(shader.shaderProgram, (prefix + "linear").c_str());
		pointLightLocs[i].quadratic = glGetUniformLocation(shader.shaderProgram, (prefix + "quadratic").c_str());
	}
}

// filter the street light with the metro lights
void sendPointLightsToShader(gps::Shader& shader) {
	shader.useShaderProgram();

	glm::vec3 camPos = myCamera.getPosition();
	// metro lights active only after entrance
	bool nearOrInMetro = (camPos.z >= 8.5f || camPos.y <= 0.2f);
	bool inMetroUnderground = (camPos.z >= 20.0f && camPos.y < -0.5f);

	int activeCount = 0;
	for (size_t i = 0; i < pointLights.size() && activeCount < MAX_SHADER_POINT_LIGHTS; i++) {
		if (pointLights[i].isMetroLight && !nearOrInMetro) {
			continue;
		}

		glm::vec3 pos = pointLights[i].position;
		if (pointLights[i].attachedToTrain) {
			pos += trainPos;
		}

		if (!pointLights[i].isMetroLight && inMetroUnderground) {
			bool isMetroEntranceCorner = (pos.x >= 10.5f);
			if (!isMetroEntranceCorner || glm::distance(pos, camPos) > 38.0f) {
				continue;
			}
		}

		if (pointLights[i].isMetroLight && glm::distance(pos, camPos) > 42.0f) {
			continue;
		}

		glm::vec3 col = pointLights[i].color;
		if (pointLights[i].attachedToTrain) {
			float northFade = glm::clamp((pos.z - 32.0f) / (36.5f - 32.0f), 0.0f, 1.0f);
			float southFade = glm::clamp((134.0f - pos.z) / (134.0f - 130.0f), 0.0f, 1.0f);
			float fade = northFade * southFade;
			if (fade <= 0.001f) {
				continue;
			}
			col *= fade;
		}
		// daytime neon light less intense, metro not affected
		if (!pointLights[i].isMetroLight) {
			float smoothDay = dayFactor * dayFactor * (3.0f - 2.0f * dayFactor);
			col *= glm::mix(1.0f, 0.15f, smoothDay);
		}

		glm::vec3 posEye = glm::vec3(view * glm::vec4(pos, 1.0f));

		const PointLightUniformLocs& loc = pointLightLocs[activeCount];
		glUniform3fv(loc.position, 1, glm::value_ptr(posEye));
		glUniform3fv(loc.color, 1, glm::value_ptr(col));
		glUniform1f(loc.constant, pointLights[i].constant);
		glUniform1f(loc.linear, pointLights[i].linear);
		glUniform1f(loc.quadratic, pointLights[i].quadratic);
		activeCount++;
	}

	glUniform1i(numPointLightsLoc, activeCount);
}

void initFlashlightUniforms(gps::Shader& shader) {
	shader.useShaderProgram();
	flashlightOnLoc = glGetUniformLocation(shader.shaderProgram, "flashlightOn");
	glUniform1i(flashlightOnLoc, flashlightOn ? 1 : 0);

	glUniform3f(glGetUniformLocation(shader.shaderProgram, "flashlight.position"),  0.0f,  0.0f,  0.0f);
	glUniform3f(glGetUniformLocation(shader.shaderProgram, "flashlight.direction"), 0.0f,  0.0f, -1.0f);
	glUniform3f(glGetUniformLocation(shader.shaderProgram, "flashlight.color"),     2.4f,  2.35f, 2.15f);
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "flashlight.cutOff"),      std::cos(glm::radians(12.5f)));
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "flashlight.outerCutOff"), std::cos(glm::radians(20.0f)));
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "flashlight.constant"),    1.0f);
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "flashlight.linear"),      0.09f);
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "flashlight.quadratic"),   0.032f);
}

// update viewport and projection matrix when resizing the window
void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "Window resized! New width: %d , and height: %d\n", width, height);
	int retinaWidth, retinaHeight;
	glfwGetFramebufferSize(window, &retinaWidth, &retinaHeight);
	if (retinaHeight == 0) {
		retinaHeight = 1;
	}
	glViewport(0, 0, retinaWidth, retinaHeight);

	myBasicShader.useShaderProgram();
	projection = glm::perspective(glm::radians(45.0f),
								  float(retinaWidth) / float(retinaHeight),
								  0.1f, 200.0f);
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}


GLboolean pressedKeys[1024];

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, GL_TRUE);
	}
	if (action == GLFW_PRESS) {
		const char* keyName = glfwGetKeyName(key, scancode);
		bool isSectionKey = (key == GLFW_KEY_WORLD_1) || (key == GLFW_KEY_GRAVE_ACCENT) || (keyName != nullptr && std::string(keyName) == "§");
		if (isSectionKey) {
			cameraFreeze = !cameraFreeze;
			if (cameraFreeze) {
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
			} else {
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
				firstMouse = true;
			}
		}

		// view mode 1 - solid (normal)
		if (key == GLFW_KEY_1) {
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			isFlat = false;
			noTexture = false;
			myBasicShader.useShaderProgram();
			glUniform1i(isFlatLoc, 0);
			glUniform1i(noTextureLoc, 0);
		}
		if (key == GLFW_KEY_2) { // view mode 2 - wireframe
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		}
		if (key == GLFW_KEY_3) { // view mode 3 - points
			glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
			glPointSize(5.0f);
		}
		if (key == GLFW_KEY_4) { // view mode 4 - toggle low-poly (flat) / smooth
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			isFlat = !isFlat;
			myBasicShader.useShaderProgram();
			glUniform1i(isFlatLoc, isFlat ? 1 : 0);
		}
		if (key == GLFW_KEY_5) { // view mode 5 - no texture (solid no texture)
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			noTexture = !noTexture;
			myBasicShader.useShaderProgram();
			glUniform1i(noTextureLoc, noTexture ? 1 : 0);
		}

		if (key == GLFW_KEY_R) { // R - toggle rain on/off
			myRain.toggle();
		}
		if (key == GLFW_KEY_V) { // V - toggle walk mode/ fly mode
			walkMode = !walkMode;
		}
		if (key == GLFW_KEY_C) { // C - prints camera coords
			glm::vec3 cameraPosition = myCamera.getPosition();
			std::cout << "X=" << cameraPosition.x << " | Y=" << cameraPosition.y << " | Z=" << cameraPosition.z << std::endl;
		}
		if (key == GLFW_KEY_N) { // N - toggle day/night
			isDay = !isDay;
			targetDayFactor = isDay ? 1.0f : 0.0f;
		}
		if (key == GLFW_KEY_L) { // L - toggle flashlight on/off
			flashlightOn = !flashlightOn;
			myBasicShader.useShaderProgram();
			glUniform1i(flashlightOnLoc, flashlightOn ? 1 : 0);
		}
		if (key == GLFW_KEY_G) { // G - toggle fog on/off
			fogEnabled = !fogEnabled;
			myBasicShader.useShaderProgram();
			glUniform1i(fogEnabledLoc, fogEnabled ? 1 : 0);
			skyboxShader.useShaderProgram();
			glUniform1i(skyboxFogEnabledLoc, fogEnabled ? 1 : 0);
			float t = dayFactor * dayFactor * (3.0f - 2.0f * dayFactor);
			float twilight = std::sin(t * 3.1415f);
			glm::vec3 clearCol = fogEnabled
				? computeFogColor(t, twilight)
				: glm::mix(glm::vec3(0.02f, 0.03f, 0.06f), glm::vec3(0.53f, 0.72f, 0.92f), t);
			glClearColor(clearCol.r, clearCol.g, clearCol.b, 1.0f);
		}
		if (key == GLFW_KEY_T && trainCooldownTimer <= 0.0f) { // T - train animation
			if (trainState == TRAIN_PARKED) {
				trainState = TRAIN_DEPARTING;
				trainCurrentSpeed = 0.0f;
			} else if (trainState == TRAIN_AWAY) {
				trainState = TRAIN_ARRIVING;
				trainCurrentSpeed = TRAIN_MAX_SPEED;
			}
		}
		if (key == GLFW_KEY_F && !presentationActive && !cameraFreeze) { // F - water bottle interaction
			if (bottleState == BOTTLE_HELD) {
				bottleState = BOTTLE_FALLING;
				bottleVel = glm::vec3(0.0f, -0.35f, 0.0f);
			} else if (bottleState == BOTTLE_ON_GROUND && isLookingAtBottle()) {
				bottleState = BOTTLE_HELD;
				bottleVel = glm::vec3(0.0f);
			} else if ((bottleState == BOTTLE_NONE || bottleState == BOTTLE_ON_GROUND) && isLookingAtBlueVending()) {
				bottlePos = VENDING_DISPENSER_POS;
				bottleVel = glm::vec3(0.0f);
				bottleRotY = 0.0f;
				bottleRotX = 0.0f;
				bottleScale = 1.0f;
				bottleState = BOTTLE_FALLING;
			}
		}
		if (key == GLFW_KEY_B && bottleState != BOTTLE_NONE) { // B - reset water bottle size
			bottleRotY = 0.0f;
			bottleRotX = 0.0f;
			bottleScale = 1.0f;
		}
		if (key == GLFW_KEY_P) { // P - starts presentation
			presentationActive = !presentationActive;
			if (presentationActive && presentationFrames.size() >= 2) {
				presentationSegment = 0;
				presentationTime = 0.0f;
				presentationDepartureTrain = false;
				presentationArrivalTrain = false;
				setCameraLookAt(presentationFrames[0].position, presentationFrames[0].target);
			} else {
				firstMouse = true;
			}
		}
	}

	if (key >= 0 && key < 1024) {
		if (action == GLFW_PRESS) {
			pressedKeys[key] = true;
		} else if (action == GLFW_RELEASE) {
			pressedKeys[key] = false;
		}
	}
}

// update mouse rotations, disabled during presentation and when mouseFreeze
void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
	if (cameraFreeze || presentationActive) {
		return;
	}

	if (firstMouse) {
		lastX = (float)xpos;
		lastY = (float)ypos;
		firstMouse = false;
	}
	float xoffset = (float)xpos - lastX;
	float yoffset = lastY - (float)ypos;
	lastX = (float)xpos;
	lastY = (float)ypos;

	float sensitivity = 0.05f;
	yoffset *= sensitivity;
	xoffset *= sensitivity;

	yaw   += xoffset;
	pitch += yoffset;

	if (pitch >  89.0f) { pitch =  89.0f; }
	if (pitch < -89.0f) { pitch = -89.0f; }

	myCamera.rotate(pitch, yaw);
}

void processMovement() {
	if (cameraFreeze || presentationActive) {
		return;
	}
	glm::vec3 oldPos = myCamera.getPosition();

	if (pressedKeys[GLFW_KEY_W]) { myCamera.move(gps::MOVE_FORWARD,  cameraSpeed, walkMode); }
	if (pressedKeys[GLFW_KEY_S]) { myCamera.move(gps::MOVE_BACKWARD, cameraSpeed, walkMode); }
	if (pressedKeys[GLFW_KEY_A]) { myCamera.move(gps::MOVE_LEFT,     cameraSpeed, walkMode); }
	if (pressedKeys[GLFW_KEY_D]) { myCamera.move(gps::MOVE_RIGHT,    cameraSpeed, walkMode); }

	glm::vec3 targetPos = myCamera.getPosition();
	if (walkMode) {
		floorY = getFloorHeight(targetPos);
		targetPos.y = floorY + eyeHeight;
	}

	// collisions
	glm::vec3 resolvedPos = oldPos;

	if (targetPos.y > resolvedPos.y) {
		glm::vec3 tryY(resolvedPos.x, targetPos.y, resolvedPos.z);
		if (!hitObstacle(tryY)) {
			resolvedPos.y = targetPos.y;
		}
	}

	glm::vec3 tryX(targetPos.x, resolvedPos.y, resolvedPos.z);
	if (!hitObstacle(tryX)) {
		resolvedPos.x = targetPos.x;
	}

	glm::vec3 tryZ(resolvedPos.x, resolvedPos.y, targetPos.z);
	if (!hitObstacle(tryZ)) {
		resolvedPos.z = targetPos.z;
	}

	if (targetPos.y < resolvedPos.y) {
		glm::vec3 tryY(resolvedPos.x, targetPos.y, resolvedPos.z);
		if (!hitObstacle(tryY)) {
			resolvedPos.y = targetPos.y;
		}
	}

	myCamera.setPosition(resolvedPos);

	// manual train movement front(I) and back(K)
	if (pressedKeys[GLFW_KEY_I]) { trainPos.z += trainSpeed; }
	if (pressedKeys[GLFW_KEY_K]) { trainPos.z -= trainSpeed; }

	// water bottle rotations and scaling
	if (bottleState == BOTTLE_HELD || bottleState == BOTTLE_ON_GROUND) {
		if (pressedKeys[GLFW_KEY_Q]) { bottleRotY -= 1.8f; }
		if (pressedKeys[GLFW_KEY_E]) { bottleRotY += 1.8f; }
		if (pressedKeys[GLFW_KEY_Z]) { bottleRotX -= 1.8f; }
		if (pressedKeys[GLFW_KEY_X]) { bottleRotX += 1.8f; }
		if (pressedKeys[GLFW_KEY_EQUAL] || pressedKeys[GLFW_KEY_KP_ADD]) {
			bottleScale = std::min(BOTTLE_MAX_SCALE, bottleScale + 0.02f);
		}
		if (pressedKeys[GLFW_KEY_MINUS] || pressedKeys[GLFW_KEY_KP_SUBTRACT]) {
			bottleScale = std::max(BOTTLE_MIN_SCALE, bottleScale - 0.02f);
		}
	}
}

void initOpenGLWindow() {
	myWindow.Create(800, 600, "OpenGL Project Core");
}

void setWindowCallbacks() {
	glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
	glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
	glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
	glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void initOpenGLState() {
	glClearColor(0.02f, 0.03f, 0.06f, 1.0f);
	int retinaHeight, retinaWidth;
	glfwGetFramebufferSize(myWindow.getWindow(), &retinaWidth, &retinaHeight);
	glViewport(0, 0, retinaWidth, retinaHeight);
	glEnable(GL_FRAMEBUFFER_SRGB);
	glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face
	glCullFace(GL_BACK); // cull back face
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

//loads the 3d Models
void initModels() {
	city_scene.LoadModel("models/city/scene.obj");
	metroTrain.LoadModel("models/metro_train/train.obj");
	waterBottle.LoadModel("models/water_bottle/bottle.obj");
}

//loads the skybox textures
void initSkybox() {
	std::vector<const GLchar*> faces;
	faces.push_back("skybox/right.png");
	faces.push_back("skybox/left.png");
	faces.push_back("skybox/top.png");
	faces.push_back("skybox/bottom.png");
	faces.push_back("skybox/back.png");
	faces.push_back("skybox/front.png");
	mySkyBox.Load(faces);
}

// compiles the shaders
void initShaders() {
	myBasicShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
	depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
	skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");

	skyboxShader.useShaderProgram();
	skyboxDayFactorLoc  = glGetUniformLocation(skyboxShader.shaderProgram, "dayFactor");
	skyboxFogEnabledLoc = glGetUniformLocation(skyboxShader.shaderProgram, "fogEnabled");
	skyboxFogColorLoc   = glGetUniformLocation(skyboxShader.shaderProgram, "fogColor");
	glUniform1f(skyboxDayFactorLoc, dayFactor);
	glUniform1i(skyboxFogEnabledLoc, fogEnabled ? 1 : 0);
	glm::vec3 initFogCol = computeFogColor(0.0f, 0.0f);
	glUniform3fv(skyboxFogColorLoc, 1, glm::value_ptr(initFogCol));
}

// shadow mapping
void initFBO() {
	glGenFramebuffers(1, &shadowMapFBO);

	glGenTextures(1, &depthMapTexture);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,
				 SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

glm::mat4 computeLightSpaceTrMatrix() {
	glm::vec3 sceneCenter = glm::vec3(7.0f, 0.0f, 4.0f);
	glm::vec3 lightPos = sceneCenter + glm::normalize(lightDir) * 28.0f;
	glm::mat4 lightView = glm::lookAt(lightPos, sceneCenter, glm::vec3(0.0f, 1.0f, 0.0f));

	const GLfloat near_plane = 0.1f, far_plane = 65.0f;
	glm::mat4 lightProjection = glm::ortho(-22.0f, 22.0f, -22.0f, 22.0f, near_plane, far_plane);

	return lightProjection * lightView;
}

void initUniforms() {
	myBasicShader.useShaderProgram();

	modelLoc        = glGetUniformLocation(myBasicShader.shaderProgram, "model");
	viewLoc         = glGetUniformLocation(myBasicShader.shaderProgram, "view");
	normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");
	projectionLoc   = glGetUniformLocation(myBasicShader.shaderProgram, "projection");

	view = myCamera.getViewMatrix();
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

	int retinaWidth, retinaHeight;
	glfwGetFramebufferSize(myWindow.getWindow(), &retinaWidth, &retinaHeight);
	projection = glm::perspective(glm::radians(45.0f),
								  (float)retinaWidth / (float)retinaHeight,
								  0.1f, 200.0f);
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	// directional light
	lightDir = glm::vec3(10.0f, 18.0f, 8.0f);
	lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

	lightColor = glm::vec3(0.12f, 0.16f, 0.28f);
	lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

	isFlatLoc = glGetUniformLocation(myBasicShader.shaderProgram, "isFlat");
	glUniform1i(isFlatLoc, isFlat ? 1 : 0);
	noTextureLoc = glGetUniformLocation(myBasicShader.shaderProgram, "noTexture");
	glUniform1i(noTextureLoc, noTexture ? 1 : 0);
	alphaOverrideLoc = glGetUniformLocation(myBasicShader.shaderProgram, "alphaOverride");
	glUniform1f(alphaOverrideLoc, 1.0f);

	cameraPosLoc = glGetUniformLocation(myBasicShader.shaderProgram, "cameraPos");
	glm::vec3 initCamPos = myCamera.getPosition();
	glUniform3fv(cameraPosLoc, 1, glm::value_ptr(initCamPos));

	lightSpaceTrMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix");
	shadowMapLoc          = glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap");
	isTrainLoc            = glGetUniformLocation(myBasicShader.shaderProgram, "isTrain");
	isBottleLoc           = glGetUniformLocation(myBasicShader.shaderProgram, "isBottle");
	glUniform1i(isBottleLoc, 0);
	cachedLightSpaceTrMatrix = computeLightSpaceTrMatrix();
	glUniformMatrix4fv(lightSpaceTrMatrixLoc, 1, GL_FALSE, glm::value_ptr(cachedLightSpaceTrMatrix));
	glUniform1i(shadowMapLoc, 3);

	// lights
	cachePointLightUniforms(myBasicShader);
	sendPointLightsToShader(myBasicShader);
	initFlashlightUniforms(myBasicShader);

	// fog
	fogEnabledLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogEnabled");
	fogColorLoc   = glGetUniformLocation(myBasicShader.shaderProgram, "fogColor");
	glUniform1i(fogEnabledLoc, fogEnabled ? 1 : 0);
	glm::vec3 initFogCol = computeFogColor(0.0f, 0.0f);
	glUniform3fv(fogColorLoc, 1, glm::value_ptr(initFogCol));
}

// renders
void renderCityScene(gps::Shader shader, bool depthPass = false) {
	shader.useShaderProgram();

	glm::mat4 modelCity = glm::mat4(1.0f);
	if (depthPass) {
		glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelCity));
	} else {
		glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelCity));
		glm::mat3 normalMatrixCity = glm::mat3(glm::inverseTranspose(view * modelCity));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixCity));
		glUniform1f(alphaOverrideLoc, 1.0f);
		glUniform1i(isTrainLoc, 0);
		glUniform1i(isBottleLoc, 0);
	}
	city_scene.Draw(shader);
}

void renderMetroTrain(gps::Shader shader, bool depthPass = false) {
	shader.useShaderProgram();

	glm::mat4 modelTrain = glm::translate(glm::mat4(1.0f), trainPos);
	if (depthPass) {
		glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelTrain));
	} else {
		glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelTrain));
		glm::mat3 normalMatrixTrain = glm::mat3(glm::inverseTranspose(view * modelTrain));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixTrain));
		glUniform1f(alphaOverrideLoc, 1.0f);
		glUniform1i(isTrainLoc, 1);
		glUniform1i(isBottleLoc, 0);
	}
	metroTrain.Draw(shader);
}

void renderWaterBottle(gps::Shader shader) {
	if (bottleState == BOTTLE_NONE) {
		return;
	}
	shader.useShaderProgram();

	glm::mat4 modelBottle = glm::mat4(1.0f);
	modelBottle = glm::translate(modelBottle, bottlePos);
	modelBottle = glm::scale(modelBottle, glm::vec3(bottleScale));
	// bottle y = 0
	modelBottle = glm::translate(modelBottle, glm::vec3(0.0f, BOTTLE_HALF_HEIGHT, 0.0f));
	modelBottle = glm::rotate(modelBottle, glm::radians(bottleRotY), glm::vec3(0.0f, 1.0f, 0.0f));
	modelBottle = glm::rotate(modelBottle, glm::radians(bottleRotX), glm::vec3(1.0f, 0.0f, 0.0f));
	modelBottle = glm::translate(modelBottle, glm::vec3(0.0f, -BOTTLE_HALF_HEIGHT, 0.0f));

	glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelBottle));
	glm::mat3 normalMatrixBottle = glm::mat3(glm::inverseTranspose(view * modelBottle));
	glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixBottle));
	glUniform1f(alphaOverrideLoc, 1.0f);
	glUniform1i(isTrainLoc, 0);
	glUniform1i(isBottleLoc, 1);

	waterBottle.Draw(shader);

	glUniform1i(isBottleLoc, 0);
}

// generates the static shadow map
void bakeStaticShadowMap() {
	depthMapShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"),
					   1, GL_FALSE, glm::value_ptr(cachedLightSpaceTrMatrix));
	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glClear(GL_DEPTH_BUFFER_BIT);

	renderCityScene(depthMapShader, true);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	int retinaWidth, retinaHeight;
	glfwGetFramebufferSize(myWindow.getWindow(), &retinaWidth, &retinaHeight);
	glViewport(0, 0, retinaWidth, retinaHeight);
}

// renders the complete scene pipeline
void renderScene() {
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	myBasicShader.useShaderProgram();

	view = myCamera.getViewMatrix();
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

	glm::vec3 camPos = myCamera.getPosition();
	glUniform3fv(cameraPosLoc, 1, glm::value_ptr(camPos));

	sendPointLightsToShader(myBasicShader);

	glActiveTexture(GL_TEXTURE3);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);

	renderCityScene(myBasicShader, false);

	bool camInMetro =
		(camPos.z >= 8.75f && camPos.x >= 13.35f && camPos.x <= 17.45f && camPos.y <= 2.65f) ||
		(camPos.z >= 12.50f && camPos.x >= 7.00f && camPos.x <= 20.50f && camPos.y <= -0.35f);
	if (camInMetro) {
		renderMetroTrain(myBasicShader, false);
	}

	renderWaterBottle(myBasicShader);

	mySkyBox.Draw(skyboxShader, view, projection);

	myRain.draw(view, projection);
}

void cleanup() {
	mySkyBox.Cleanup();
	glDeleteTextures(1, &depthMapTexture);
	glDeleteFramebuffers(1, &shadowMapFBO);
	myWindow.Delete();
}

int main(int argc, const char * argv[]) {
	try {
		initOpenGLWindow();
	} catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	initOpenGLState();
	initModels();
	initSkybox();
	initShaders();
	initFBO();
	myRain.init(myCamera.getPosition());
	initUniforms();
	bakeStaticShadowMap();
	setWindowCallbacks();

	glCheckError();
	while (!glfwWindowShouldClose(myWindow.getWindow())) {
		double currentTime = glfwGetTime();
		float deltaTime = float(currentTime - lastTime);
		lastTime = currentTime;

		processMovement();
		updatePresentation(deltaTime);
		updateTrain(deltaTime);
		updateBottle(deltaTime);
		updateDayNight(deltaTime);
		myRain.update(deltaTime, myCamera.getPosition());
		renderScene();

		glfwPollEvents();
		glfwSwapBuffers(myWindow.getWindow());

		glCheckError();
	}

	cleanup();

	return EXIT_SUCCESS;
}
