#pragma once

#include "Mesh.h"

class Model
{
public: 
	bool load(const std::string& filename);
	void draw(ID3D12GraphicsCommandList* commandList) const;

	const std::string& getTextureFile() const { return textureFile; }
	const Vector3& getCentre() const { return center; }
	float getRadius() const { return radius; }

private:
	std::vector<Mesh> meshes;
	std::string textureFile;

	Vector3 center = Vector3::Zero;
	float radius = 1.0f;
};
