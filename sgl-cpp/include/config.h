#pragma once

struct GlobalConfig {
	int width;
	int height;
	int bounces;
	int kdMaxDepth;
	float sahTraversalCost;
	float sahIntersectionCost;
};

extern GlobalConfig hostConfig;

void uploadConfigToGPU(const GlobalConfig& cpuConfig);