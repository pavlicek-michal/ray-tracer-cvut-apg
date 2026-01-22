//---------------------------------------------------------------------------
// testapp.cpp
// Testing file for the Simple Graphics Library (SGL)
// Date:  2016/10/24
// Author: Jaroslav Sloup
// Author: Jaroslav Krivanek, Jiri Bittner, CTU Prague
// Edited: Jakub Hendrich, Daniel Meister, CTU Prague
//---------------------------------------------------------------------------

#include <nlohmann/json.hpp>
using json = nlohmann::json;
#include "config.h"
#include <fstream>

#define GL_SILENCE_DEPRECATION 1
#define RUN_UNIT_TESTS true

// #define TEST3
// #define TEST4
// #define TEST5
// #define TEST6

#ifdef TEST3
#define WIDTH 512
#define HEIGHT 512
// #define TEST_3A
#define TEST_3B
// #define TEST_3C
#endif

#ifdef TEST4
#define WIDTH 512
#define HEIGHT 512
#define TEST_4A
#define TEST_4B
#define TEST_4C
#endif

#ifdef TEST5
#define WIDTH 512
#define HEIGHT 512
#define TEST_5A
#define TEST_5B
#define TEST_5C
#define TEST_5D
#endif

#ifdef TEST6
#define WIDTH 512
#define HEIGHT 512
#define TEST_6A
#define TEST_6B
// #define TEST_6C
#endif

#if !defined(USE_GUI) && defined(_MSC_VER)
#define USE_GUI 1
#endif

#ifdef TEST_0A
#define USE_VIEWPORT 0
#endif

#ifndef WIDTH
#define WIDTH 800
#endif
#ifndef HEIGHT
#define HEIGHT 600
#endif

#define _USE_MATH_DEFINES
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>

#if USE_GUI
#if defined(__APPLE__)
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#endif

#include "nffread.h"
#include "nffstore.h"
#include "sgl.h"
#include "timer.h"

using namespace std;

#define PRINTVAR(a) cerr << #a "\t" << a << endl;

/// Main windows parameters
#define TITLE "SGL Test Application"
#define NUM_CONTEXTS 8

static int _contexts[10];

float tx = 0, ty = 0, tz = 0, tstep = 0.2;
float rot = M_PI / 3, rotstep = 0.1;

unsigned int Width = WIDTH, Height = HEIGHT;

unsigned int runMultiplier;
unsigned int resolutionDivisor;

/// helper class for sgluLookAt
class Vector3 {
  public:
	float x, y, z;
	Vector3(float xx, float yy, float zz) : x(xx), y(yy), z(zz) {}
	inline friend float SqrMagnitude(const Vector3& v) {
		return v.x * v.x + v.y * v.y + v.z * v.z;
	}
	Vector3& operator/=(float A) {
		float a = 1.0f / A;
		x *= a;
		y *= a;
		z *= a;
		return *this;
	}
	inline friend Vector3 CrossProd(const Vector3& A, const Vector3& B) {
		return Vector3(A.y * B.z - A.z * B.y, A.z * B.x - A.x * B.z,
		               A.x * B.y - A.y * B.x);
	}
};

typedef unsigned char uint8;
typedef unsigned int uint;

/// Stores framebuffer as uncompressed .tga image
void WriteTGA(const char* aFilename) {
	float* data = (float*)sglGetColorBufferPointer();
	if (data == NULL) {
		cerr << "No color buffer data to output into " << aFilename << endl;
		return;
	}

	uint resX = Width;
	uint resY = Height;
	char header[18];
	header[0] = 0;
	header[1] = 0;
	header[2] = 2;
	header[3] = 0;
	header[4] = 0;
	header[5] = 0;
	header[6] = 0;
	header[7] = 0;
	header[8] = 0;
	header[9] = 0;
	header[10] = 0;
	header[11] = 0;
	header[12] = static_cast<uint8>(resX % 0x100);
	header[13] = static_cast<uint8>(resX / 0x100);
	header[14] = static_cast<uint8>(resY % 0x100);
	header[15] = static_cast<uint8>(resY / 0x100);
	header[16] = 24;
	header[17] = 0; // set to 32 to flip the image

	std::ofstream outFile;
	outFile.open(aFilename, std::ios::binary);
	if (!outFile) {
		// throw std::exception("Could not open required file");
		cerr << "Could not open required file " << aFilename << endl;
	}

	outFile.write(reinterpret_cast<char*>(&header), 18);

	for (uint i = 0; i < (3 * resX * resY);) {
		uint8 r, g, b;
		r = static_cast<uint8>(std::max(0.f, std::min(1.f, data[i++])) * 255.f);
		g = static_cast<uint8>(std::max(0.f, std::min(1.f, data[i++])) * 255.f);
		b = static_cast<uint8>(std::max(0.f, std::min(1.f, data[i++])) * 255.f);
		outFile.write(reinterpret_cast<char*>(&b), sizeof(uint8));
		outFile.write(reinterpret_cast<char*>(&g), sizeof(uint8));
		outFile.write(reinterpret_cast<char*>(&r), sizeof(uint8));
	}

	outFile.flush();
	outFile.close();
}

// ==========================================================================
//  Test cases
// ==========================================================================

/// like gluLookAt
void sgluLookAt(float eyex, float eyey, float eyez, float centerx,
                float centery, float centerz, float upx, float upy, float upz) {
	float sqrmag;

	/* Make rotation matrix */

	/* Z vector */
	Vector3 z(eyex - centerx, eyey - centery, eyez - centerz);
	sqrmag = SqrMagnitude(z);
	if (sqrmag)
		z /= sqrtf(sqrmag);

	/* Y vector */
	Vector3 y(upx, upy, upz);

	/* X vector = Y cross Z */
	Vector3 x(CrossProd(y, z));

	sqrmag = SqrMagnitude(x);
	if (sqrmag)
		x /= sqrtf(sqrmag);

	/* Recompute Y = Z cross X */
	y = CrossProd(z, x);

	sqrmag = SqrMagnitude(y);
	if (sqrmag)
		y /= sqrtf(sqrmag);

	float m[] = {x.x,
	             y.x,
	             z.x,
	             0, // col 1
	             x.y,
	             y.y,
	             z.y,
	             0, // col 2
	             x.z,
	             y.z,
	             z.z,
	             0,                                     // col 3
	             -eyex * x.x - eyey * x.y - eyez * x.z, // col 4
	             -eyex * y.x - eyey * y.y - eyez * y.z, // col 4
	             -eyex * z.x - eyey * z.y - eyez * z.z, // col 4
	             1.0};                                  // col 4

	sglMultMatrix(m);
}

/// like gluPerspective
void sgluPerspective(float fovy, float aspect, float zNear, float zFar) {
	fovy *= (3.1415926535 / 180);
	float h2 = tan(fovy / 2) * zNear;
	float w2 = h2 * aspect;
	sglFrustum(-w2, w2, -h2, h2, zNear, zFar);
}

/// NFF drawing test
float RayTraceScene(const char* scenename, unsigned int iter = 1) {
	NFFStore nffstore(false);
	Timer timer;

	FILE* f = fopen(scenename, "rt");
	if (!f) {
		cerr << "Could not open " << scenename << " for reading." << std::endl;
		return 0;
	}

	char errstring[4000];
	if (ReadNFF(f, errstring, &nffstore) < 0) {
		cerr << "Error in NFF file " << scenename << ":\n"
		     << errstring << std::endl;
		fclose(f);
		return 0;
	}
	fclose(f);

	cout << "NFF file " << scenename << " successfully parsed." << endl;

	timer.Restart();

	// projection transformation
	sglMatrixMode(SGL_PROJECTION);
	sglLoadIdentity();
	// modelview transformation
	sglMatrixMode(SGL_MODELVIEW);
	sglLoadIdentity();

	/// BEGIN SCENE DEFINITION
	sglBeginScene();
	// iterate over all the geometry from the NFF file
	NFFStore::TMatGroupList::const_iterator giter = nffstore.matgroups.begin();
	for (; giter != nffstore.matgroups.end(); ++giter) {
		const NFFStore::Material& m = giter->material;
		sglMaterial(m.col.r, m.col.g, m.col.b, m.kd, m.ks, m.shine, m.T, m.ior);

		/// store all polygons (converted into triangles)
		const NFFStore::TriangleList& tlist = giter->geometry;
		NFFStore::TriangleList::const_iterator titer = tlist.begin();
		for (; titer != tlist.end(); ++titer) {
			const NFFStore::Triangle& t = *titer;
			sglBegin(SGL_POLYGON);
			for (int i = 0; i < 3; i++)
				sglVertex3f(t.vertices[i].x, t.vertices[i].y, t.vertices[i].z);
			sglEnd();
		}

		/// store spheres
		const NFFStore::SphereList& slist = giter->spheres;
		NFFStore::SphereList::const_iterator siter = slist.begin();
		for (; siter != slist.end(); ++siter) {
			const NFFStore::Sphere& s = *siter;
			sglSphere(s.center.x, s.center.y, s.center.z, s.radius);
		}
	}

	// iterate over all point lights from the NFF file
	std::list<NFFStore::PointLight>::const_iterator liter =
	    nffstore.pointLights.begin();
	for (; liter != nffstore.pointLights.end(); ++liter) {
		const NFFStore::PointLight& l = *liter;
		sglPointLight(l.position.x, l.position.y, l.position.z, l.intensity.r,
		              l.intensity.g, l.intensity.b);
	}

	// iterate over all the geometry from the NFF file
	NFFStore::TLightGroupList::const_iterator aliter =
	    nffstore.lightgroups.begin();
	for (; aliter != nffstore.lightgroups.end(); ++aliter) {
		sglEmissiveMaterial(aliter->intensity.r, aliter->intensity.g,
		                    aliter->intensity.b, aliter->atten.x,
		                    aliter->atten.y, aliter->atten.z);

		/// store all polygons (converted into triangles)
		const NFFStore::TriangleList& tlist = aliter->geometry;
		NFFStore::TriangleList::const_iterator titer = tlist.begin();
		for (; titer != tlist.end(); ++titer) {
			const NFFStore::Triangle& t = *titer;
			sglBegin(SGL_POLYGON);
			for (int i = 0; i < 3; i++)
				sglVertex3f(t.vertices[i].x, t.vertices[i].y, t.vertices[i].z);
			sglEnd();
		}
	}

	if (nffstore.envMap.cols) {
		sglEnvironmentMap(nffstore.envMap.width, nffstore.envMap.height,
		                  nffstore.envMap.cols);
	}

	sglEndScene();
	/// END SCENE DEFINITION

	sglAreaMode(SGL_FILL);
	sglEnable(SGL_DEPTH_TEST);
	sglClearColor(nffstore.bg_col.r, nffstore.bg_col.g, nffstore.bg_col.b, 1);
	sglClear(SGL_COLOR_BUFFER_BIT | SGL_DEPTH_BUFFER_BIT);

	// set the viewport transform
	sglViewport(0, 0, Width, Height);

	// setup the camera using appopriate projection transformation
	// note that the resolution stored in the nff file is ignored
	sglMatrixMode(SGL_PROJECTION);
	sglLoadIdentity();
	sgluPerspective(nffstore.angle, (float)Width / Height, 1.0, 1800.0);

	// modelview transformation
	sglMatrixMode(SGL_MODELVIEW);
	sglLoadIdentity();
	sgluLookAt(nffstore.from.x, nffstore.from.y, nffstore.from.z, nffstore.at.x,
	           nffstore.at.y, nffstore.at.z, nffstore.up.x, nffstore.up.y,
	           nffstore.up.z);

	// compute a ray traced image and store it in the color buffer
	for (unsigned int i = 0; i < runMultiplier; i++)
		sglRayTraceScene();

	return timer.RealTime();
}

/// Init SGL
void Init(void) {
	sglInit();
	for (int i = 0; i < 10; i++)
		_contexts[i] = -1;
	for (int i = 0; i < NUM_CONTEXTS; i++)
		_contexts[i] = sglCreateContext(Width, Height);
	sglSetContext(_contexts[0]);
}

/// Clean up SGL
void CleanUp(void) {
	/// destroys all created contexts
	sglFinish();
}

#if USE_GUI
////////// GLUT bindings //////////////

/// redraw the main window - copy pixels from the current SGL context
void myDisplay(void) {
	float* cb = sglGetColorBufferPointer();

	if (cb)
		glDrawPixels(Width, Height, GL_RGB, GL_FLOAT, cb);

	// swap buffers (float buffering)
	glutSwapBuffers();
}

/// called upon window size change
void myReshape(int width, int height) {
	glViewport(0, 0, width, height);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(-1.0F, 1.0F, -1.0F, 1.0F);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
}

/// Callback for processing special key input
void mySpecial(int key, int x, int y) {
	/// rotate and translate cubes in test 2C
	switch (key) {
	case GLUT_KEY_LEFT:
		tx -= tstep;
		break;
	case GLUT_KEY_UP:
		ty += tstep;
		break;
	case GLUT_KEY_RIGHT:
		tx += tstep;
		break;
	case GLUT_KEY_DOWN:
		ty -= tstep;
		break;
	case GLUT_KEY_PAGE_UP:
		tz += tstep;
		break;
	case GLUT_KEY_PAGE_DOWN:
		tz -= tstep;
		break;
	case 'r':
		rot += rotstep;
		break;
	}

	sglSetContext(_contexts[5]);
	sglClearColor(0, 0, 0, 1);
	sglClear(SGL_COLOR_BUFFER_BIT | SGL_DEPTH_BUFFER_BIT);
	// DrawTestScene2C();

	glutPostRedisplay();
}

/// Callback for processing keyboard input
void myKeyboard(unsigned char key, int x, int y) {
	switch (key) {
	// application finishes upon pressing q
	case 'r':
		mySpecial(key, x, y);
		break;
	case 'q':
	case 'Q':
	case 27:
		CleanUp();
		exit(0);
		break;
	case '0':
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
	case '9': {
		sglSetContext(_contexts[key - '0']);
		sglEErrorCode err = sglGetError();
		if (err != SGL_NO_ERROR)
			cerr << "Failed to switch context: " << sglGetErrorString(err)
			     << endl;
	}
		glutPostRedisplay();
		break;
	}
}

#endif

std::string g_sceneFileName = "cornell-blocks.nff";

GlobalConfig hostConfig;
void loadConfig(const std::string& path) {
	std::ifstream f(path);
	if (!f.is_open()) {
		std::cerr << "Failed to open " << path << std::endl;
		return;
	}

	try {
		json data = json::parse(f);

		// 1. Window Block
		if (data.contains("window")) {
			auto& win = data["window"];
			if (win.contains("width"))
				Width = win["width"];
			if (win.contains("height"))
				Height = win["height"];
		}

		// 2. Render Block
		if (data.contains("render")) {
			auto& rnd = data["render"];
			if (rnd.contains("bounces")) {
				hostConfig.bounces = rnd["bounces"];
				std::cout << "Render Bounces: " << rnd["bounces"] << std::endl;
			}
			if (rnd.contains("strategy")) {
				useGPU = true;
				if (rnd["strategy"] == "no-kd") {
					KDstrat = KDStrategy::None;
				} else if (rnd["strategy"] == "kd-stack") {
					KDstrat = KDStrategy::Stack;
				} else if (rnd["strategy"] == "kd-restart") {
					KDstrat = KDStrategy::Restart;
				} else if (rnd["strategy"] == "kd-short-stack") {
					KDstrat = KDStrategy::ShortStack;
				} else if (rnd["strategy"] == "cpu") {
					useGPU = false;
				}
			}
		}

		// 3. KD-Tree Block
		if (data.contains("kdtree")) {
			auto& kd = data["kdtree"];
			if (kd.contains("max_depth")) {
				hostConfig.kdMaxDepth = kd["max_depth"];
				std::cout << "KD Max Depth: " << kd["max_depth"] << std::endl;
			}
			if (kd.contains("sah_cost_traversal")) {
				hostConfig.sahTraversalCost = kd["sah_cost_traversal"];
				std::cout << "SAH Traversal Cost: " << kd["sah_cost_traversal"]
				          << std::endl;
			}
			if (kd.contains("sah_cost_intersection")) {
				hostConfig.sahIntersectionCost = kd["sah_cost_intersection"];
				std::cout << "SAH Intersection Cost: "
				          << kd["sah_cost_intersection"] << std::endl;
			}
		}

		// 4. Scene Block
		if (data.contains("scene")) {
			auto& scn = data["scene"];
			if (scn.contains("file")) {
				g_sceneFileName = scn["file"].get<std::string>();
			}
			if (scn.contains("runMultiplier"))
				runMultiplier = scn["runMultiplier"];
		}

		if (data.contains("benchmark")) {
			auto& bmrk = data["benchmark"];
			if (bmrk.contains("warmup_frames")) {
				hostConfig.warmupFrames = bmrk["warmup_frames"];
				std::cout << "hostConfig.warmupFrames: "
				          << hostConfig.warmupFrames << std::endl;
			}
			if (bmrk.contains("iterations")) {
				hostConfig.iterations = bmrk["iterations"];
				std::cout << "hostConfig.iterations: " << hostConfig.iterations
				          << std::endl;
			}
			if (bmrk.contains("collect_statistics")) {
				hostConfig.collectStatistics = bmrk["collect_statistics"];
				std::cout << "hostConfig.collectStatistics: "
				          << hostConfig.collectStatistics << std::endl;
			}
			if (bmrk.contains("output_mode")) {
				if (bmrk["output_mode"] == "color") {
					hostConfig.outputMode = OutputMode::COLOR;
				} else if (bmrk["output_mode"] == "heatmap") {
					hostConfig.outputMode = OutputMode::HEATMAP;
				} else {
					hostConfig.outputMode = OutputMode::HEATMAP;
				}

				std::cout << "hostConfig.outputMode: " << hostConfig.outputMode
				          << std::endl;
			}
		}

		uploadConfigToGPU(hostConfig);
	} catch (const json::parse_error& e) {
		std::cerr << "JSON Parse Error: " << e.what() << std::endl;
	}
}

int main(int argc, char** argv) {
	loadConfig("config.json");

	// Logic verification
	std::cout << "GPU Enabled: " << (useGPU ? "Yes" : "No") << "\n";
	std::cout << "KD Strategy: " << (int)KDstrat << "\n";

#if USE_GUI
	// Initialize GLUT
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
	glutInitWindowPosition(5, 50);
	glutInitWindowSize(Width, Height);

	// Create main window and set callbacks
	glutCreateWindow(TITLE);
	glutDisplayFunc(myDisplay);
	glutReshapeFunc(myReshape);
	glutKeyboardFunc(myKeyboard);
	glutSpecialFunc(mySpecial);
#endif

	// init SGL
	Init();

	// run and benchmark the tests
	Timer timer;
	double totalTime = 0;

	if (g_sceneFileName.length() > 0) {
		cout << "loading scene..." << flush;

		/// read in the NFF file
		sglSetContext(_contexts[1]);
		double time = RayTraceScene(g_sceneFileName.c_str(), runMultiplier);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;

		std::string strategy;
		if (KDstrat == KDStrategy::None) {
			strategy = "_cpu";
		} else if (KDstrat == KDStrategy::Stack) {
			strategy = "_stack";
		} else if (KDstrat == KDStrategy::Restart) {
			strategy = "_restart";
		} else if (KDstrat == KDStrategy::ShortStack) {
			strategy = "_short_stack";
		}
		WriteTGA(("results/" + g_sceneFileName + strategy +
		          std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		             .c_str());
	}

#ifdef TEST_3A
	{
		cout << "test 3a..." << flush;

		/// read in the NFF file
		const char* sceneFile = "sphere.nff";
		sglSetContext(_contexts[1]);
		double time = RayTraceScene(sceneFile, runMultiplier);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test3a" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_3B
	{
		cout << "test 3b..." << flush;

		/// read in the NFF file
		const char* sceneFile = "cornell.nff";
		sglSetContext(_contexts[2]);
		double time = RayTraceScene(sceneFile, runMultiplier);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test3b" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_3C
	{
		cout << "test 3c..." << flush;

		/// read in the NFF file
		const char* sceneFile = "floor_sph.nff";
		sglSetContext(_contexts[3]);
		double time = RayTraceScene(sceneFile, runMultiplier);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test3c" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_4A
	{
		cout << "test 4a..." << flush;

		/// read in the NFF file
		const char* sceneFile = "cornell-blocks.nff";
		sglSetContext(_contexts[3]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test4a" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_4B
	{
		cout << "test 4b..." << flush;

		/// read in the NFF file
		const char* sceneFile = "cornell-spheres-raytrace.nff";
		sglSetContext(_contexts[4]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test4b" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_4C
	{
		cout << "test 4c..." << flush;

		/// read in the NFF file
		const char* sceneFile = "cornell-spheres-crazy.nff";
		sglSetContext(_contexts[5]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test4c" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_5A
	{
		cout << "test 5a..." << flush;

		/// read in the NFF file
		const char* sceneFile = "cornell-blocks-arealight.nff";
		sglSetContext(_contexts[0]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test5a" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_5B
	{
		cout << "test 5b..." << flush;

		/// read in the NFF file
		const char* sceneFile = "cornell-blocks-arealight-color.nff";
		sglSetContext(_contexts[1]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test5b" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_5C
	{
		cout << "test 5c..." << flush;

		/// read in the NFF file
		const char* sceneFile = "basilica.nff";
		sglSetContext(_contexts[2]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test5c" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_5D
	{
		cout << "test 5d..." << flush;

		/// read in the NFF file
		const char* sceneFile = "uffizi.nff";
		sglSetContext(_contexts[3]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test5d" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif

#ifdef TEST_6A
	{
		cout << "test 6a..." << flush;

		/// read in the NFF file
		const char* sceneFile = "million_blocks_mirror.nff";
		sglSetContext(_contexts[0]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test6a" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif
#ifdef TEST_6B
	{
		cout << "test 6b..." << flush;

		/// read in the NFF file
		const char* sceneFile = "million_blocks.nff";
		sglSetContext(_contexts[0]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test6b" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif
#ifdef TEST_6C
	{
		cout << "test 6c..." << flush;

		/// read in the NFF file
		const char* sceneFile = "rabbit.nff";
		sglSetContext(_contexts[0]);
		double time = RayTraceScene(sceneFile);
		totalTime += time;

		cout << "done in " << time << " sec." << endl;
		WriteTGA(
		    ("results/test6c" + std::string(useGPU ? "_gpu.tga" : "_cpu.tga"))
		        .c_str());
	}
#endif
	cout << "TotalTime : " << totalTime << endl;

#if USE_GUI
	// execute main application loop for event processing
	glutMainLoop();
#endif

	CleanUp();

	return 0;
}
