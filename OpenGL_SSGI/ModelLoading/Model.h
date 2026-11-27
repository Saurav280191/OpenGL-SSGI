#pragma once
#include "afx.h"
#include "Mesh.h"
#include "Transform.h"
#include "Texture.h"

#include "tiny_obj_loader.h"
#include "tiny_gltf.h"

#include "GameObject.h"

struct MaterialInfo
{
	// Material name
	std::string name = "";

	// Colors
	glm::vec3 ambientColor = glm::vec3(0.0f);		// Ka
	glm::vec3 diffuseColor = glm::vec3(0.0f);		// Kd
	glm::vec3 specularColor = glm::vec3(0.0f);		// Ks
	glm::vec3 emmisiveColor = glm::vec3(0.0f);		// Ke(Can be used later)

	float shininess = 0.0f;							// Ns(Can be used later)
	float opacity = 1.0f;							// 1 == opaque; 0 == fully transparent
	
	// Textures
	Texture* ambientMap = nullptr;					
	Texture* diffuseMap = nullptr;					
	Texture* specularMap = nullptr;					
	Texture* normalMap = nullptr; 					
	Texture* reflectionMap = nullptr;				
	Texture* metallicRoughnessMap = nullptr;		
	Texture* opacityMap = nullptr;

	//float ior;									// index of refracion
	//int illum;									// illum(Can be used later)
	float roughness;								// [0, 1] default 0
	float metallic;									// [0, 1] default 0
	//float sheen;									// [0, 1] default 0
	//float clearcoat_thickness;					// [0, 1] default 0
	//float clearcoat_roughness;					// [0, 1] default 0
	//float anisotropy;								// aniso. [0, 1] default 0
	//float anisotropy_rotation;					// anisor. [0, 1] default 0

	//Texture* specular_highlight_texname = nullptr;// map_Ns
	//Texture* bump_texname = nullptr;				// map_bump, map_Bump, bump
	//Texture* displacement_texname = nullptr;		// disp
	//Texture* alpha_texname = nullptr;				// map_d
	//Texture* reflection_texname = nullptr;		// refl


	//Texture* sheen_texname = nullptr;				// map_Ps
	//Texture* emissive_texname = nullptr;			// map_Ke
	//Texture* normal_texname = nullptr;			// norm. For normal mapping.
};

class Model : public GameObject
{
public:
	Model(std::string _name);
	~Model();

	void LoadObj(std::string _filepath, std::string _materialerialFolderPath = "", int _numInstances = 1);	
	void LoadGLTF(std::string _filepath, int _numInstances = 1);

	void Initialize(int _numInstances) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram);
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelmaterialrices);
	void Delete();
	void SetName(std::string _name);

	std::vector<Mesh*> GetMeshes();
	const std::unordered_map<int, MaterialInfo> GetMaterialInfoMap() { return mMaterialInfoMap;  };
protected:
	void ProcessObjMaterials(const std::vector<tinyobj::material_t>& _tinyObjmaterialerials, std::string _materialerialFolderPath = "");
	void ProcessObjMeshes(const tinyobj::attrib_t& attrib, const std::vector<tinyobj::shape_t>& shapes, int _numInstances);

	void ProcessGLTFMeshes(const tinygltf::Model& _model, int _numInstances);
	void ProcessGLTFMaterials(const tinygltf::Model& _model);
	
	Texture* LoadTextureFromIndex(const tinygltf::Model& _model, int _texIndex);

	Texture* LoadTextureFromIndex(const tinygltf::Model& _model, int _texIndex, GLint _internalFormat, GLenum _format);

	Texture* LoadCachedTexture(const std::string& _path, bool _srgb = false);

	bool mActive;			// Update and Render only get called when mActive is true

	// Unordered map of material id and material info
	std::unordered_map<int, MaterialInfo> mMaterialInfoMap;
	// Processed meshes
	std::vector<Mesh*> mMeshes;

private:
	std::string mName;
};