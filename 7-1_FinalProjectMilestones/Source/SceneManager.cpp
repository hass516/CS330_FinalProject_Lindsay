///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
//	Edited by: Hassan Lindsay November 20, 2025
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

void SceneManager::LoadSceneTextures()
{
	// Load textures for the scene

	// Milestone Four: load textures for the desk and monitor screen
	CreateGLTexture("textures/desk.jpg", "deskWoodTexture");
	CreateGLTexture("textures/screen.jpg", "monitorScreenTexture");
	CreateGLTexture("textures/macstudio.jpg", "macTexture");      // Mac Studio body 

	// after the texture image data is loaded into memory, the
	// loaded textures need to be bound to texture slots - there
	// are a total of 16 available slots for scene textures
	BindGLTextures();
}

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  This method is used for configuring the various material
 *  settings for all of the objects within the 3D scene.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	/*** STUDENTS - add the code BELOW for defining object materials. ***/
	/*** There is no limit to the number of object materials that can ***/
	/*** be defined. Refer to the code in the OpenGL Sample for help  ***/

	// clear so repeated PrepareScene() calls don?t duplicate
	m_objectMaterials.clear();

	// helper to keep code compact
	auto add = [&](const std::string& tag, glm::vec3 d, glm::vec3 s, float sh) {
		OBJECT_MATERIAL m;
		m.tag = tag;
		m.diffuseColor = d;   // base color (used by ambient+diffuse)
		m.specularColor = s;   // highlight color/strength
		m.shininess = sh;  // larger = tighter highlight
		m_objectMaterials.push_back(m);
		};

	// simple palette to show lighting differences
	add("ground", glm::vec3(0.85f, 0.85f, 0.85f), glm::vec3(0.05f, 0.05f, 0.05f), 4.0f);
	add("metal", glm::vec3(0.75f, 0.75f, 0.78f), glm::vec3(0.90f, 0.90f, 0.95f), 64.0f);
	add("plasticRed", glm::vec3(0.85f, 0.12f, 0.12f), glm::vec3(0.20f, 0.20f, 0.20f), 8.0f);
	add("plasticBlue", glm::vec3(0.12f, 0.25f, 0.85f), glm::vec3(0.18f, 0.18f, 0.25f), 8.0f);


}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is called to add and configure the light
 *  sources for the 3D scene.  There are up to 4 light sources.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	if (m_pShaderManager == NULL)
		return;

	// Tell shader to use lighting
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// We will enable textures per-object; default to false here
	m_pShaderManager->setBoolValue(g_UseTextureName, false);

	// Not using directional or spotlight for now
	m_pShaderManager->setBoolValue("directionalLight.bActive", false);
	m_pShaderManager->setBoolValue("spotLight.bActive", false);

	// --------------------------------------------------------
	// Point light 0: main white key light, up/left/front
	// --------------------------------------------------------
	m_pShaderManager->setVec3Value("pointLights[0].position",
		glm::vec3(-6.0f, 6.0f, 6.0f));   // <-- fixed index
	m_pShaderManager->setVec3Value("pointLights[0].ambient",
		glm::vec3(0.10f, 0.10f, 0.10f));
	m_pShaderManager->setVec3Value("pointLights[0].diffuse",
		glm::vec3(0.90f, 0.90f, 0.90f));
	m_pShaderManager->setVec3Value("pointLights[0].specular",
		glm::vec3(1.00f, 1.00f, 1.00f));
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);

	// --------------------------------------------------------
	// Point light 1: bluish fill light, down/right/back
	// --------------------------------------------------------
	m_pShaderManager->setVec3Value("pointLights[1].position",
		glm::vec3(5.0f, 2.5f, -4.0f));
	m_pShaderManager->setVec3Value("pointLights[1].ambient",
		glm::vec3(0.05f, 0.06f, 0.10f));
	m_pShaderManager->setVec3Value("pointLights[1].diffuse",
		glm::vec3(0.20f, 0.35f, 0.80f)); // colored light
	m_pShaderManager->setVec3Value("pointLights[1].specular",
		glm::vec3(0.30f, 0.50f, 0.90f));
	m_pShaderManager->setBoolValue("pointLights[1].bActive", true);

	// Disable the unused point light slots (shader defines 5)
	for (int i = 2; i < 5; ++i)
	{
		std::string base = "pointLights[" + std::to_string(i) + "]";
		m_pShaderManager->setBoolValue((base + ".bActive").c_str(), false);
	}

	// --------------------------------------------------------
	// Point light 2: Ambient backlight behind monitors
	// Soft warm-white glow spreading across the back wall
	// --------------------------------------------------------
	m_pShaderManager->setVec3Value("pointLights[2].position",
		glm::vec3(0.0f, 6.0f, -25.0f)); // behind wall

	m_pShaderManager->setVec3Value("pointLights[2].ambient",
		glm::vec3(0.20f, 0.20f, 0.25f));  // soft cool/neutral glow

	m_pShaderManager->setVec3Value("pointLights[2].diffuse",
		glm::vec3(0.30f, 0.30f, 0.34f));

	m_pShaderManager->setVec3Value("pointLights[2].specular",
		glm::vec3(0.10f, 0.10f, 0.10f));

	m_pShaderManager->setBoolValue("pointLights[2].bActive", true);
}
/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// load the textures for the 3D scene
	LoadSceneTextures();

	// define material properties for objects
	DefineObjectMaterials();

	// configure lights for the scene
	SetupSceneLights();

	// load basic meshes once
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadBoxMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Desk surface: use ground material so light interacts with wood
	SetShaderMaterial("ground");
	// Milestone Four: apply dark wood texture to the desk surface
	SetShaderTexture("deskWoodTexture");
	// Tile the wood across the desk so it looks like planks
	SetTextureUVScale(3.0f, 2.0f);

	//SetShaderColor(1, 1, 1, 1);   // no tint

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();  // desk

	// ======================================================
// BACK WALL
// ======================================================

// big vertical plane behind the monitors
	scaleXYZ = glm::vec3(40.0f, 1.0f, 18.0f);
	XrotationDegrees = -90.0f;        
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 9.0f, -20.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// medium gray wall
	SetShaderColor(0.45f, 0.45f, 0.45f, 1.0f);
	m_basicMeshes->DrawPlaneMesh();
	
	/****************************************************************/


	// ======================================================
  // *** MILESTONE TWO COMPLEX OBJECT ***
  // Pokémon Great Ball + Stand
  // ======================================================

  // ---- Base Cylinder ----
	scaleXYZ = glm::vec3(2.0f, 0.4f, 2.0f);     // radiusX, height, radiusZ
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 0.0f, -12.0f);   // sitting on floor/desk

	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);
	SetShaderColor(0.82f, 0.82f, 0.82f, 1.0f);           // black base
	m_basicMeshes->DrawCylinderMesh();

	// ---- Poke Ball Sphere ----
// ---- Poké Ball Upper Half (Red) ----
	scaleXYZ = glm::vec3(1.4f, 0.7f, 1.4f);     // half-height sphere
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 2.25f, -12.0f);   // slightly higher for top half

	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("plasticRed");
	// red upper half
	SetShaderColor(1.0f, 0.0f, 0.0f, 1.0f);
	m_basicMeshes->DrawSphereMesh();

	// ---- Poké Ball Lower Half (White) ----
	scaleXYZ = glm::vec3(1.4f, 0.7f, 1.4f);     // half-height sphere
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 1.55f, -12.0f);   // slightly lower for bottom half

	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// white lower half
	SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
	m_basicMeshes->DrawSphereMesh();

	// ---- Poké Ball Button Ring (Black) ----
	scaleXYZ = glm::vec3(0.35f, 0.35f, 0.1f);   // wider in X/Y, shallow in Z
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	// Slightly in front of the ball (toward the camera)
	positionXYZ = glm::vec3(0.0f, 1.9f, -11.4f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// black ring base
	SetShaderColor(0.0f, 0.0f, 0.0f, 1.0f);
	m_basicMeshes->DrawSphereMesh();

	// ---- Middle black band around the ball ----
	scaleXYZ = glm::vec3(1.9f, 0.2f, 1.9f);     // slightly smaller than the base
	// rotations stay 0
	positionXYZ = glm::vec3(0.0f, 1.9f, -12.0f);   // same height as ball center

	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);
	SetShaderColor(0.0f, 0.0f, 0.0f, 1.0f);        // black band
	m_basicMeshes->DrawCylinderMesh();

	// ---- Poké Ball Button (White) ----
	scaleXYZ = glm::vec3(0.22f, 0.22f, 0.08f);   // slightly smaller than ring
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	// Slightly further out from the ring
	positionXYZ = glm::vec3(0.0f, 1.9f, -11.2f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// white button
	SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
	m_basicMeshes->DrawSphereMesh();

	// ======================================================
// MAC STUDIO (textured box)
// ======================================================

// Mac Studio proportions: wider than tall, short, deep
	scaleXYZ = glm::vec3(2.3f, 1.2f, 2.3f);     // width, height, depth

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// position it between the monitors, behind the Poké Ball
	positionXYZ = glm::vec3(-4.0f, 0.75f, -14.8f);   // sits on desk, slightly behind ball

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ
	);

	SetShaderMaterial("metal");
	// Apply Mac Studio texture
	SetShaderTexture("macTexture");
	SetTextureUVScale(1.0f, 1.0f);

	// Draw the Mac Studio cube
	m_basicMeshes->DrawBoxMesh();


	// ======================================================
	   // LEFT APPLE CINEMA DISPLAY (screen + stand)
	   // ======================================================

	// Screen (2x size)
	scaleXYZ = glm::vec3(12.0f, 7.0f, 0.4f);       // 2x width and height
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	// move a little further left and slightly up
	positionXYZ = glm::vec3(-7.5f, 5.5f, -18.0f);

	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Milestone Four: Apple wallpaper texture on the monitor screen
	SetShaderTexture("monitorScreenTexture");
	SetTextureUVScale(1.0f, 1.0f);   // map the image once to the screen

	// light gray bezel
	//SetShaderColor(0.80f, 0.80f, 0.82f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	// Stand base

	// Stand base (wider to match bigger screen)
	scaleXYZ = glm::vec3(3.5f, 0.25f, 1.8f);
	positionXYZ = glm::vec3(-7.5f, 0.25f, -18.2f);

	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);
	SetShaderColor(0.70f, 0.70f, 0.72f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	// Stand neck (left)
	scaleXYZ = glm::vec3(0.6f, 2.125f, 0.6f);         // thin and tall column
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	// centered above the base, between base and screen
	positionXYZ = glm::vec3(-7.5f, 1.4375f, -18.1f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.80f, 0.80f, 0.82f, 1.0f);   // same light gray as base
	m_basicMeshes->DrawBoxMesh();

	// ======================================================
	// RIGHT APPLE CINEMA DISPLAY (screen + stand)
	// ======================================================

	// Screen
	scaleXYZ = glm::vec3(12.0f, 7.0f, 0.4f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	// mirror on the right side
	positionXYZ = glm::vec3(7.5f, 5.5f, -18.0f);

	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// after SetTransformations(...)
	SetShaderTexture("monitorScreenTexture");
	SetTextureUVScale(1.0f, 1.0f);

	//SetShaderColor(0.80f, 0.80f, 0.82f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	// Stand base
	scaleXYZ = glm::vec3(3.5f, 0.25f, 1.8f);
	positionXYZ = glm::vec3(7.5f, 0.25f, -18.2f);

	SetTransformations(scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);
	SetShaderColor(0.70f, 0.70f, 0.72f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	// Stand neck (right)
	scaleXYZ = glm::vec3(0.6f, 2.125f, 0.6f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	// centered above the base, between base and screen
	positionXYZ = glm::vec3(7.5f, 1.4375f, -18.1f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.80f, 0.80f, 0.82f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

// ======================================================
// APPLE MAGIC KEYBOARD
// ======================================================

// Keyboard base a thin, wide box
	scaleXYZ = glm::vec3(8.0f, 0.25f, 2.5f);    // width, height, depth
	XrotationDegrees = -2.0f;                  // slight tilt (toward camera)
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(-1.5f, 0.25f, -7.0f);   // centered in front of Poké Ball

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

	// Light aluminum color
	SetShaderColor(0.82f, 0.82f, 0.85f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	// Keyboard key plane subtle darker shade
	scaleXYZ = glm::vec3(7.6f, 0.05f, 2.2f);
	XrotationDegrees = -2.0f;
	positionXYZ = glm::vec3(-1.5f, 0.32f, -7.0f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.75f, 0.75f, 0.78f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	// Key bed single white Apple-style top plate
	//scaleXYZ = glm::vec3(7.4f, 0.05f, 2.1f);   // slightly smaller than base
	//XrotationDegrees = -2.0f;
	//YrotationDegrees = 0.0f;
	//ZrotationDegrees = 0.0f;
	//positionXYZ = glm::vec3(-2.0f, 0.32f, -7.0f);  // just above the base

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);       // bright white keys
	m_basicMeshes->DrawBoxMesh();

// ======================================================
// APPLE MAGIC MOUSE
// ======================================================

// Mouse top shell (white glossy hump)
	scaleXYZ = glm::vec3(1.2f, 0.45f, 2.0f);     // width, height, length
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(4.2f, 0.55f, -7.0f);   // to the right of keyboard

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);       // white glossy mouse top
	m_basicMeshes->DrawSphereMesh();

	// Mouse base (dark underside)
	scaleXYZ = glm::vec3(1.25f, 0.1f, 2.05f);
	positionXYZ = glm::vec3(4.2f, 0.45f, -7.0f);

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.15f, 0.15f, 0.17f, 1.0f);    // dark gray / black
	m_basicMeshes->DrawBoxMesh();

}
