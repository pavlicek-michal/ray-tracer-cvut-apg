#pragma once
#include <array>

/// Vector struct with 4 floats
struct Vector
{
  // allows accessing data either like
  // v[0] or v.x
  union
  {
    std::array<float, 4> data = {0};
    struct
    {
      float x, y, z, w;
    };
  };

  /// Access to raw data
  float &operator[](int i) { return data[i]; }

  /// Access to raw data (const)
  const float &operator[](int i) const { return data[i]; }
};

/// 4x4 Matrix struct
struct Matrix
{
  /// Matrix data stored column-by-column
  std::array<float, 16> data = {0};

  /// Access to raw data
  float *getPointer() { return data.data(); }

  /// Access to raw data (const)
  const float *getPointer() const { return data.data(); }

  Matrix() {}

  /// Access to raw data
  float &operator[](int i) { return data[i]; }

  /// Access to raw data (const)
  const float &operator[](int i) const { return data[i]; }
};

/// Vector-matrix multiplication
/**
  Multiplies the given matrix by the given vector (M*v).
*/
Vector operator*(const Matrix &m, const Vector &v);
/// Matrix-matrix multiplication
/**
  Multiplies the given matrices (m1*m2).
*/
Matrix operator*(const Matrix &m1, const Matrix &m2);

/// Identity matrix constant
static const Matrix IDENTITY = []
{
  Matrix m;
  m.data = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  return m;
}();
