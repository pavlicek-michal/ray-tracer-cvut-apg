#pragma once

enum OutputMode { COLOR, HEATMAP };

struct GlobalConfig {
	int width;
	int height;
	int bounces;
	int kdMaxDepth;
	float sahTraversalCost;
	float sahIntersectionCost;

	// benchmark
	int warmupFrames;
	int iterations;
	int collectStatistics;
	OutputMode outputMode;
};

extern GlobalConfig hostConfig;

void uploadConfigToGPU(const GlobalConfig& cpuConfig);