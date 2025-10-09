#include <sgl_math.h>
#include <sgl_context.h>

Vector operator*(const Matrix &m, const Vector &v) {
  Vector result;

  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 4; j++) {
      result[i] += v[j] * m[j * 4 + i];
    }
  }

  return result;
}

Matrix operator*(const Matrix &m1, const Matrix &m2) {
  Matrix result;

  for (int col = 0; col < 4; ++col) {
    for (int row = 0; row < 4; ++row) {
      float sum = 0;
      for (int k = 0; k < 4; ++k) {
        sum += m1[k * 4 + row] * m2[col * 4 + k];
      }
      result[col * 4 + row] = sum;
    }
  }
  return result;
}

Matrix identityMatrix() {
  Matrix m;
  m.data = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  return m;
}





