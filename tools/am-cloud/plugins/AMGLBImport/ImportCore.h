#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace amglb {
constexpr size_t MaxFileBytes = 32 * 1024 * 1024;
constexpr size_t MaxInputTriangles = 50000;
constexpr size_t MaxOutputQuads = 100000;
constexpr size_t MaxVertices = 250000;
constexpr size_t MaxParts = 256;

struct Error : std::runtime_error { using std::runtime_error::runtime_error; };
struct LimitError : Error { using Error::Error; };
struct ImportOptions {
    size_t targetPatches = 0; // Zero preserves full density; otherwise a best-effort budget.
    bool omitUnpaired = false;
    size_t partNumber = 0; // 0 for the whole scene, otherwise a 1-based source part.
    bool fitSplines = false; // Nonzero target only. Preserve the legacy path at zero.
};
struct Vec3 {
    double x = 0, y = 0, z = 0;
    Vec3 operator+(Vec3 b) const { return {x+b.x,y+b.y,z+b.z}; }
    Vec3 operator-(Vec3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    Vec3 operator*(double s) const { return {x*s,y*s,z*s}; }
};
double Dot(Vec3 a, Vec3 b);
Vec3 Cross(Vec3 a, Vec3 b);
double Length(Vec3 a);
Vec3 Unit(Vec3 a);
bool Finite(Vec3 a);

struct Material {
    std::string name;
    std::array<double,4> color{.8,.8,.8,1};
    double metallic = 0, roughness = .5;
};
struct Face {
    std::array<uint32_t,4> vertex{};
    uint32_t count = 3, material = 0;
    bool hasUV = false, hasNormals = false;
    std::array<std::array<double,2>,4> uv{};
    std::array<Vec3,4> normals{};
};
struct Part {
    std::string name;
    std::vector<Vec3> vertices;
    std::vector<Face> faces;
    // Empty for welded parts. Otherwise maps intentional seam copies to the
    // original vertex in this part; unrelated coincident points stay invalid.
    std::vector<uint32_t> seamSource;
    // Directed by the two neighboring vertices, independent of spline reversal.
    // A rim and a longitudinal rail can have different tangents at the same CP.
    std::vector<std::array<uint32_t,3>> smoothTurns;
};
struct SplinePath {
    std::vector<uint32_t> vertex;
    bool closed = false;
    std::vector<bool> smooth; // Empty means all peaked.
};
struct SplinePlan {
    std::vector<SplinePath> paths;
    std::vector<size_t> occurrences;
    size_t edges = 0, highValenceVertices = 0;
};
struct MaterialGroup {
    uint32_t material = 0;
    std::vector<uint32_t> vertices;
    std::vector<size_t> faces;
};
struct Plan {
    std::vector<Part> parts;
    std::vector<Material> materials;
    std::vector<std::string> notes;
    size_t inputTriangles = 0, pairedQuads = 0, curvedPairs = 0, subdividedComponents = 0;
    size_t outputQuads = 0, vertices = 0;
    size_t seamedParts = 0, seamEdges = 0, seamCopies = 0;
    size_t reducedTriangles = 0, omittedTriangles = 0, omittedParts = 0, densityAttempts = 0;
    size_t targetPatches = 0;
    size_t fittedShells = 0, fittedQuads = 0;
    Vec3 minimum{}, maximum{};
};
// Parsing and conversion never call the A:M SDK or open external GLB resources.
Plan ReadGLB(const std::vector<uint8_t>& bytes);
void ValidateSource(const Plan& plan);
void ConvertToQuads(Plan& plan,bool omitUnpaired=false);
Plan BuildImportPlan(const Plan& source,const ImportOptions& options);
void ValidatePlan(Plan& plan);
// Editable cm per unit. The file dialog supplies the name without its extension.
double SuggestedScale(const std::string& fileStem);
// Apply native float precision before touching the host. Disconnected shells
// can touch. Only tracked seam copies may coincide within one shell.
std::vector<std::array<float,3>> PreparePositions(const Part& part,double scale,bool mirror);
// Each mesh edge occurs exactly once. Three-way junctions have two CP records:
// one through-spline and one ending spline, never three overlapping splines.
// Every quad boundary spans at least two distinct spline paths. A path
// never visits the same attachment twice, even on a closed loop.
SplinePlan RouteSplines(const Part& part);
// A:M colors groups of CPs. Every quad enclosed by a group's CPs must have
// that group's material, including quads incidentally enclosed by shared CPs.
std::vector<MaterialGroup> GroupMaterials(const Part& part);
std::string SafeName(const char* utf8, const std::string& fallback);
}
