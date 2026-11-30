#include "Model.h"
#include "Texture.h"
#include "tiny_obj_loader.h"
#include "tiny_gltf.h"
#include "Application.h"

Model::Model(std::string _name) : GameObject(_name),
    mActive(true),
	mMaterialInfoMap({}),
    mMeshes({})
{
    
}

Model::~Model()
{
#ifdef _DEBUG
    std::cout << "Deleting model\n";
#endif
}

void Model::LoadObj(std::string _filepath, std::string _materialFolderPath, int _numInstances)
{
    auto tStart = std::chrono::high_resolution_clock::now();

    std::string modelFilePath = Application::GetInstance()->GetApplicationDir()
        + std::string("/")
        + _filepath;

    std::string materialFilePath = Application::GetInstance()->GetApplicationDir()
        + std::string("/")
        + _materialFolderPath;

    tinyobj::ObjReaderConfig reader_config;
    reader_config.mtl_search_path = materialFilePath;
    reader_config.triangulate = true;

    tinyobj::ObjReader reader;

    if (!reader.ParseFromFile(modelFilePath, reader_config))
    {
        if (!reader.Error().empty())
        {
            std::cerr << "TinyObjReader Error: " << reader.Error() << std::endl;
        }

        throw std::runtime_error("Failed to load .obj file.");
    }

    if (!reader.Warning().empty())
    {
        std::cout << "TinyObjReader Warning: " << reader.Warning() << std::endl;
    }

    auto tParsed = std::chrono::high_resolution_clock::now();

    const auto& attrib = reader.GetAttrib();
    const auto& shapes = reader.GetShapes();
    const auto& materials = reader.GetMaterials();

    // Process materials
    if (_materialFolderPath != "")
    {
        ProcessObjMaterials(materials, _materialFolderPath);
    }

    auto tMaterials = std::chrono::high_resolution_clock::now();

    // Process meshes
    ProcessObjMeshes(attrib, shapes, _numInstances);

    auto tMeshes = std::chrono::high_resolution_clock::now();

    // Print load timings
    auto ms = [](auto _a, auto _b)
        {
            return std::chrono::duration<double, std::milli>(_b - _a).count();
        };

    std::cout << "---- LoadObj: " << _filepath << " ----\n"
        << "OBJ parse:  " << ms(tStart, tParsed) << " ms\n"
        << "Materials:  " << ms(tParsed, tMaterials) << " ms\n"
        << "Meshes:     " << ms(tMaterials, tMeshes) << " ms\n"
        << "Total:      " << ms(tStart, tMeshes) << " ms\n";
}

void Model::ProcessObjMaterials(const std::vector<tinyobj::material_t>& _tinyObjMaterials, std::string _materialFolderPath)
{
    mMaterialInfoMap.clear();

    // Process material info
    int materialIndex = 0;
    
    for (const auto& tinyObjMaterial : _tinyObjMaterials)
    {
        MaterialInfo materialInfo;

        // Name
        materialInfo.name = tinyObjMaterial.name;

        // Colors
        {
            materialInfo.ambientColor = { tinyObjMaterial.ambient[0], tinyObjMaterial.ambient[1], tinyObjMaterial.ambient[2] };
            materialInfo.diffuseColor = { tinyObjMaterial.diffuse[0], tinyObjMaterial.diffuse[1], tinyObjMaterial.diffuse[2] };
            materialInfo.specularColor = { tinyObjMaterial.specular[0], tinyObjMaterial.specular[1], tinyObjMaterial.specular[2] };
            materialInfo.emissiveColor = { tinyObjMaterial.emission[0], tinyObjMaterial.emission[1], tinyObjMaterial.emission[2] };
        }

        materialInfo.shininess = tinyObjMaterial.shininess;
        //materialInfo.ior = tinyObjMaterial.ior;
        //materialInfo.illum = tinyObjMaterial.illum;
        //materialInfo.opacity = tinyObjMaterial.dissolve;        
        //materialInfo.roughness = tinyObjMaterial.roughness;
        //materialInfo.metallic = tinyObjMaterial.metallic;
        //materialInfo.sheen = tinyObjMaterial.sheen;
        //materialInfo.clearcoat_thickness = tinyObjMaterial.clearcoat_thickness;
        //materialInfo.clearcoat_roughness = tinyObjMaterial.clearcoat_roughness;
        //materialInfo.anisotropy = tinyObjMaterial.anisotropy;
        //materialInfo.anisotropy_rotation = tinyObjMaterial.anisotropy_rotation;

        // Textures
        {
            auto load = [&](const std::string& _texName, bool _srgb) -> Texture*
                {
                    if (_texName.empty())
                    {
                        return nullptr;
                    }
                    return LoadCachedTexture(_materialFolderPath + _texName, _srgb);
                };

            materialInfo.ambientMap = load(tinyObjMaterial.ambient_texname,         true);
            materialInfo.diffuseMap = load(tinyObjMaterial.diffuse_texname,         true);
            materialInfo.specularMap = load(tinyObjMaterial.specular_texname,       true);
            materialInfo.reflectionMap = load(tinyObjMaterial.reflection_texname,   true);
            materialInfo.opacityMap = load(tinyObjMaterial.alpha_texname, false);

            materialInfo.normalMap = nullptr; //load(tinyObjMaterial.bump_texname);
            materialInfo.metallicRoughnessMap = load(tinyObjMaterial.roughness_texname, false);
            if (Texture* metallic = load(tinyObjMaterial.metallic_texname, false))
            {
                materialInfo.metallicRoughnessMap = metallic;
            }
        }
        
        if (materialInfo.diffuseMap && materialInfo.diffuseColor == glm::vec3(0.0f))
        {
            materialInfo.diffuseColor = glm::vec3(1.0f);
        }

        mMaterialInfoMap.insert({ materialIndex++, materialInfo });
    }
}

void Model::ProcessObjMeshes(const tinyobj::attrib_t& attrib,
    const std::vector<tinyobj::shape_t>& shapes,
    int _numInstances)
{
    mMeshes.clear();

    for (const auto& shape : shapes)
    {
        const size_t numFaces = shape.mesh.num_face_vertices.size();

        std::vector<size_t> faceOffsets(numFaces);
        size_t offset = 0;
        for (size_t f = 0; f < numFaces; f++)
        {
            faceOffsets[f] = offset;
            offset += shape.mesh.num_face_vertices[f];
        }

        std::unordered_map<int, std::vector<size_t>> materialToFaces;
        for (size_t f = 0; f < numFaces; f++)
        {
            int matId = (shape.mesh.material_ids.size() > f) ? shape.mesh.material_ids[f] : -1;
            materialToFaces[matId].push_back(f);
        }

        for (const auto& [matId, faces] : materialToFaces)
        {
            std::vector<Vertex> vertices;
            std::vector<uint32_t> indices;
            vertices.reserve(faces.size() * 3);
            indices.reserve(faces.size() * 3);

            for (size_t f : faces)
            {
                if (shape.mesh.num_face_vertices[f] != 3)
                {
                    continue;
                }

                const size_t indexOffset = faceOffsets[f];

                glm::vec3 p[3];
                glm::vec2 uv[3] = { glm::vec2(0.0f), glm::vec2(0.0f), glm::vec2(0.0f) };
                tinyobj::index_t idx[3];

                for (int v = 0; v < 3; v++)
                {
                    idx[v] = shape.mesh.indices[indexOffset + v];

                    p[v] = glm::vec3(
                        attrib.vertices[3 * idx[v].vertex_index + 0],
                        attrib.vertices[3 * idx[v].vertex_index + 1],
                        attrib.vertices[3 * idx[v].vertex_index + 2]);

                    if (idx[v].texcoord_index >= 0)
                    {
                        uv[v].x = attrib.texcoords[2 * idx[v].texcoord_index + 0];
                        uv[v].y = attrib.texcoords[2 * idx[v].texcoord_index + 1];
                    }
                }

                glm::vec3 faceNormal = glm::cross(p[1] - p[0], p[2] - p[0]);
                if (glm::dot(faceNormal, faceNormal) > 1e-12f)
                {
                    faceNormal = glm::normalize(faceNormal);
                }
                else
                {
                    faceNormal = glm::vec3(0.0f, 1.0f, 0.0f);
                }

                for (int v = 0; v < 3; v++)
                {
                    glm::vec3 normal = faceNormal;
                    if (idx[v].normal_index >= 0)
                    {
                        normal = glm::normalize(glm::vec3(
                            attrib.normals[3 * idx[v].normal_index + 0],
                            attrib.normals[3 * idx[v].normal_index + 1],
                            attrib.normals[3 * idx[v].normal_index + 2]));
                    }

                    vertices.emplace_back(p[v], normal, uv[v]);
                    indices.push_back((uint32_t)indices.size());
                }
            }

            Mesh* mesh = new Mesh();
            mesh->ComputeTangents(vertices, indices);
            mesh->Create(vertices, indices, _numInstances);

            if (matId >= 0 && mMaterialInfoMap.count(matId))
            {
                const auto& mat = mMaterialInfoMap[matId];
                auto* m = mesh->GetMaterial();

                m->SetAlbedoColor(mat.diffuseColor);
                m->SetAlbedoMap(mat.diffuseMap);
                m->SetNormalMap(mat.normalMap);
                m->SetMetallicRoughnessMap(mat.metallicRoughnessMap);
                m->SetOpacity(mat.opacity);
                m->SetOpacityMap(mat.opacityMap);
                m->SetEmissiveColor(mat.emissiveColor);
            }

            mMeshes.push_back(mesh);
        }
    }
}

void Model::LoadGLTF(std::string _filepath, int _numInstances)
{
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err, warn;

    bool ok = loader.LoadBinaryFromFile(&model, &err, &warn, _filepath);

    if (!warn.empty())
        std::cout << "Warn: " << warn << std::endl;

    if (!err.empty())
        std::cout << "Err: " << err << std::endl;

    if (!ok)
        std::cout << "Failed to load glTF" << std::endl;

    // Clear previous data
    mMeshes.clear();
    mMaterialInfoMap.clear();
    
    // Process materials
    ProcessGLTFMaterials(model);
    
    // Process meshes
    ProcessGLTFMeshes(model, _numInstances);

    std::cout << "Loaded glTF successfully: " << _filepath << std::endl;
}

void Model::ProcessGLTFMeshes(const tinygltf::Model& _model, int _numInstances)
{
    for (const auto& mesh : _model.meshes)
    {
        for (const auto& primitive : mesh.primitives)
        {
            std::vector<Vertex> vertices;
            std::vector<uint32_t> indices;

            // Load indices
            {
                const tinygltf::Accessor& accessor = _model.accessors[primitive.indices];
                const tinygltf::BufferView& view = _model.bufferViews[accessor.bufferView];
                const tinygltf::Buffer& buffer = _model.buffers[view.buffer];

                const unsigned char* dataPtr = buffer.data.data() + view.byteOffset + accessor.byteOffset;

                for (size_t i = 0; i < accessor.count; i++)
                {
                    uint32_t index = 0;
                    if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT)
                        index = ((uint16_t*)dataPtr)[i];
                    else if (accessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT)
                        index = ((uint32_t*)dataPtr)[i];

                    indices.push_back(index);
                }
            }

            // Helpers lambda function to convert to glm::vec
            auto ReadVecN = [&](int accessorIndex, int vertexIndex, int N) -> const float*
                {
                    if (accessorIndex < 0) 
                        return nullptr;
                    
                    const auto& accessor = _model.accessors[accessorIndex];
                    const auto& view = _model.bufferViews[accessor.bufferView];
                    const auto& buffer = _model.buffers[view.buffer];

                    size_t stride = accessor.ByteStride(view);

                    if (stride == 0) 
                        stride = N * sizeof(float);

                    const unsigned char* data = buffer.data.data() + view.byteOffset + accessor.byteOffset;
                    
                    return reinterpret_cast<const float*>(data + vertexIndex * stride);
                };

            auto ReadVec2 = [&](int accessorIndex, int vertexIndex) -> glm::vec2 {
                const float* f = ReadVecN(accessorIndex, vertexIndex, 2);
                return f ? glm::vec2(f[0], f[1]) : glm::vec2(0);
                };

            auto ReadVec3 = [&](int accessorIndex, int vertexIndex) -> glm::vec3 {
                const float* f = ReadVecN(accessorIndex, vertexIndex, 3);
                return f ? glm::vec3(f[0], f[1], f[2]) : glm::vec3(0);
                };

            auto ReadVec4 = [&](int accessorIndex, int vertexIndex) -> glm::vec4 {
                const float* f = ReadVecN(accessorIndex, vertexIndex, 4);
                return f ? glm::vec4(f[0], f[1], f[2], f[3]) : glm::vec4(0);
                };

            // Accessors
            int posAccessor = primitive.attributes.at("POSITION");
            int normalAccessor = primitive.attributes.count("NORMAL") ? primitive.attributes.at("NORMAL") : -1;
            int uvAccessor = primitive.attributes.count("TEXCOORD_0") ? primitive.attributes.at("TEXCOORD_0") : -1;
            int tangentAccessor = primitive.attributes.count("TANGENT") ? primitive.attributes.at("TANGENT") : -1;

            const tinygltf::Accessor& posAcc = _model.accessors[posAccessor];

            // Build vertices
            for (int i = 0; i < posAcc.count; i++)
            {
                glm::vec3 pos = ReadVec3(posAccessor, i);
                glm::vec3 normal = ReadVec3(normalAccessor, i);
                glm::vec2 uv = ReadVec2(uvAccessor, i);

                Vertex v(pos, normal, uv);
                
                v.tangent = glm::vec4(0, 0, 0, 1);

                if (tangentAccessor >= 0)
                {
                    // glTF tangent is already MikkTSpace
                    glm::vec4 t = ReadVec4(tangentAccessor, i);

                    // Ensure normal exists
                    if (glm::length2(normal) > 0.0f)
                    {
                        glm::vec3 T = glm::normalize(glm::vec3(t));
                        v.tangent = glm::vec4(T, t.w);
                    }
                    else
                    {
                        // Fallback if normal is missing
                        v.tangent = glm::vec4(1, 0, 0, 1);
                    }
                }

                vertices.push_back(v);
            }

            // Create Mesh
            Mesh* mesh = new Mesh();
            
            if (tangentAccessor < 0)
            {
                mesh->ComputeTangents(vertices, indices);
            }
 
            mesh->Create(vertices, indices, _numInstances);

            // Assign material
            if (primitive.material >= 0 && mMaterialInfoMap.count(primitive.material))
            {
                const auto& materialInfo = mMaterialInfoMap[primitive.material];
                auto* material = mesh->GetMaterial();

                material->SetAlbedoColor(materialInfo.diffuseColor);
                material->SetAlbedoMap(materialInfo.diffuseMap);
                material->SetMetallicRoughnessMap(materialInfo.metallicRoughnessMap);                
                material->SetNormalMap(materialInfo.normalMap);
            }

            mMeshes.push_back(mesh);
        }
    }
}

void Model::ProcessGLTFMaterials(const tinygltf::Model& _model)
{
    int materialIndex = 0;

    for (const auto& mat : _model.materials)
    {
        MaterialInfo info;

        info.name = mat.name;

        // Base color
        if (mat.pbrMetallicRoughness.baseColorFactor.size() == 4)
        {
            info.diffuseColor = glm::vec3(
                mat.pbrMetallicRoughness.baseColorFactor[0],
                mat.pbrMetallicRoughness.baseColorFactor[1],
                mat.pbrMetallicRoughness.baseColorFactor[2]
            );
        
            info.opacity = static_cast<float>(mat.pbrMetallicRoughness.baseColorFactor[3]);
        }

        info.metallic = static_cast<float>(mat.pbrMetallicRoughness.metallicFactor);
        info.roughness = static_cast<float>(mat.pbrMetallicRoughness.roughnessFactor);

        // Diffuse texture
        info.diffuseMap = LoadTextureFromIndex(_model, mat.pbrMetallicRoughness.baseColorTexture.index);
        
        // Metallic Roughness texture
        info.metallicRoughnessMap = LoadTextureFromIndex(_model, mat.pbrMetallicRoughness.metallicRoughnessTexture.index, GL_COMPRESSED_RGBA_BPTC_UNORM, GL_RGBA);
        
        // Normal map
        info.normalMap = LoadTextureFromIndex(_model, mat.normalTexture.index);

        // Emissive map
        info.emissiveColor = glm::vec3(mat.emissiveFactor[0], mat.emissiveFactor[1], mat.emissiveFactor[2]);

        mMaterialInfoMap.insert({ materialIndex++, info });
    }
}

Texture* Model::LoadTextureFromIndex(const tinygltf::Model& _model, int _texIndex)
{
        if (_texIndex < 0)
            return nullptr;

        const tinygltf::Texture& tex = _model.textures[_texIndex];
        const tinygltf::Image& img = _model.images[tex.source];

        Texture* texture = new Texture();

        if (texture->LoadFromMemory(img.image.data(), img.width, img.height, img.component))
        {
            return texture;
        }

        delete texture;

        return nullptr;
}

Texture* Model::LoadTextureFromIndex(const tinygltf::Model& _model, int _texIndex, GLint _internalFormat, GLenum _format)
{
    if (_texIndex < 0)
        return nullptr;

    const tinygltf::Texture& tex = _model.textures[_texIndex];
    const tinygltf::Image& img = _model.images[tex.source];

    Texture* texture = new Texture();

    if (texture->LoadFromMemory(img.image.data(), img.width, img.height, img.component, _internalFormat, _format))
    {
        return texture;
    }

    delete texture;

    return nullptr;
}

Texture* Model::LoadCachedTexture(const std::string& _path, bool _srgb)
{
    static std::unordered_map<std::string, Texture*> sCache;

    auto it = sCache.find(_path);
    if (it != sCache.end())
    {
        return it->second;
    }

    Texture* tex = new Texture();
    if (!tex->Load(_path, _srgb))
    {
        delete tex;
        tex = nullptr;
    }

    sCache[_path] = tex;
    return tex;
}

void Model::Initialize(int _numInstances)
{
    // Not in use for model
}

void Model::Render(const Ref<ShaderProgram>& _shaderProgram)
{
    if (mActive)
    {
//#ifdef _DEBUG
//        glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, mName.c_str());
//#endif
        for (auto& mesh : mMeshes)
        {            
            mesh->Render(_shaderProgram);
        }

//#ifdef _DEBUG
//        glPopDebugGroup();
//#endif
    }
}

void Model::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
    if (mActive)
    {
        for (auto& mesh : mMeshes)
        {
            mesh->Render(_shaderProgram, _modelMatrices);
        }
    }
}

void Model::Delete()
{
    // Clear materials info map
    mMaterialInfoMap.clear();

    // Delete meshes
    for (size_t i = mMeshes.size() - 1; i > 0; i--)
    {
        mMeshes[i]->Delete();
        delete mMeshes[i];
        mMeshes[i] = nullptr;
    }

    // Clear meshes
    mMeshes.clear();
}

void Model::SetName(std::string _name)
{
    mName = _name;
}

std::vector<Mesh*> Model::GetMeshes()
{
    return mMeshes;
}
