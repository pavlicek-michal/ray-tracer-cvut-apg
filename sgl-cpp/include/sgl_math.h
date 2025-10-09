#pragma once
#include <array>

struct Vector {
  // allows accessing data either like
  // v[0] or v.x
  union {
    std::array<float, 4> data = {0};
    struct {
      float x, y, z, w;
    };
  };

  float &operator[](int i) { return data[i]; }

  const float &operator[](int i) const { return data[i]; }
};

struct Matrix {
  std::array<float, 16> data = {0};

  float *getPointer() { return data.data(); }

  const float *getPointer() const { return data.data(); }

  Matrix() {}

  float &operator[](int i) { return data[i]; }

  const float &operator[](int i) const { return data[i]; }
};

Vector operator*(const Matrix &m, const Vector &v);
Matrix operator*(const Matrix &m1, const Matrix &m2);

static const Matrix IDENTITY = [] {
  Matrix m;
  m.data = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  return m;
}();
