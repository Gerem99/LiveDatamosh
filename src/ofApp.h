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
	void exit(ofEventArgs &e);

	void setupVideoPlayers();
	void updateSources();
	void processDatamosh();
	void pixelSort(cv::Mat& mat);
	void cellSort(cv::Mat& mat);
	
	// GUI Actions
	void loadVideoA();
	void loadVideoB();

	// Logic States
	bool isFrozen = false;
	bool wrap = false; // Add wrap state
	bool rules[3][3] = { {true, true, true}, {true, false, true}, {true, true, true} }; // Example rules
	enum SourceType { SOURCE_WEBCAM, SOURCE_FILE, SOURCE_SYPHON };
	SourceType currentSourceA, currentSourceB;

	// Objects
	ofVideoGrabber videoGrabberA, videoGrabberB; 
	ofVideoPlayer filePlayerA, filePlayerB;    
	
	ofxSyphonServer syphonServer;
	ofxSyphonClient syphonClient;
	ofFbo syphonFbo;
	ofPixels syphonPixels;
	
	ofTexture moshedTexture;
	cv::Mat prevFrame, accumulatedMat;
	ofxCv::FlowFarneback flow;

	// GUI members
	ofxPanel gui;
    ofxFloatSlider moshStrength, feedback, mixAB, effectParam, sortThreshold;
    ofxIntSlider pixelateSize, posterizeLevels, sortDir;
    ofxIntSlider logicMode, sortLower, sortHigher; // Remove if not needed
    ofxIntSlider blockSize; // New slider for block size
    ofxFloatSlider sortIntensity; // New slider for intensity
    ofxToggle doMosh, doInvert, doThreshold, doPixelate, doPosterize, doEdges, doPixelSort, doCellSort, doWrap; // Remove doWrap if not needed
    ofxButton btnLoadA, btnLoadB;

    string pathA = "videoA.mp4";
    string pathB = "videoA.mp4";

	int width, height;
};
