#pragma once
#include "ofMain.h"
#include "ofxGui.h"
#include "ofxSyphon.h"

#ifdef NO
#undef NO
#endif
#include "ofxCv.h"

class ofApp : public ofBaseApp {   
public:
	void setup();
	void update();
	void draw();
	void keyPressed(int key);
	void keyReleased(int key);
	void exit(ofEventArgs &e);

	void setupVideoPlayers();
	void updateSources();
	void processDatamosh();
	void pixelSort(cv::Mat& mat);

	// Logic States
	bool isGlitching = false;
	bool isFrozen = false;
	enum EffectType { EFFECT_NONE, EFFECT_THRESHOLD, EFFECT_INVERT, EFFECT_PIXELATE, EFFECT_POSTERIZE, EFFECT_EDGES, EFFECT_PIXELSORT };
	EffectType currentEffect = EFFECT_NONE;
	enum SourceType { SOURCE_WEBCAM, SOURCE_FILE, SOURCE_SYPHON };
		SourceType currentSourceA;
		SourceType currentSourceB;
	// Objects
	ofVideoGrabber videoGrabberA;
	ofVideoGrabber videoGrabberB; 
	ofVideoPlayer filePlayerA;
	ofVideoPlayer filePlayerB;    
	
	ofxSyphonServer syphonServer;
	ofxSyphonClient syphonClient;
	ofFbo syphonFbo;
	ofPixels syphonPixels;
	
	ofTexture moshedTexture;
	
	cv::Mat prevFrame;
	cv::Mat accumulatedMat;
	ofxCv::FlowFarneback flow;
	
	ofxPanel gui;
	ofxFloatSlider guiMoshStrength, guiFeedback, guiEffectParam, guiMix, guiSortThreshold;
	ofxIntSlider guiPixelate, guiPosterize, guiSortDirection;
	ofxIntSlider guiLevels, guiWinsize, guiIterations;
	ofxFloatSlider guiPolySigma;
	int width, height;
};
