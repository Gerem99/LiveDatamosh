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
	
	// GUI Actions
	void loadVideoA();
	void loadVideoB();

	// Logic States
	bool isFrozen = false;
	enum SourceType { SOURCE_WEBCAM, SOURCE_FILE, SOURCE_SYPHON };
	SourceType currentSourceA, currentSourceB;

	// Objects
	ofVideoGrabber videoGrabberA, videoGrabberB; 
	ofVideoPlayer filePlayerA, filePlayerB;    
	
	ofxSyphonServer syphonServer;
	ofxSyphonClient syphonClientA;
    ofxSyphonClient syphonClientB;
    ofxSyphonServerDirectory syphonDirectory; 
    vector<ofxSyphonServerDescription> serverList; 
    ofxIntSlider serverSelector; 
	ofFbo syphonFboA, syphonFboB;
	ofPixels syphonPixelsA, syphonPixelsB;
	
	ofTexture moshedTexture;
	cv::Mat prevFrame, accumulatedMat;
	ofxCv::FlowFarneback flow;

	// GUI members
	ofxPanel gui;
    ofxFloatSlider moshStrength, feedback, mixAB, effectParam, sortThreshold;
    ofxIntSlider pixelateSize, posterizeLevels, sortDir;
    ofxToggle doMosh, doInvert, doThreshold, doPixelate, doPosterize, doEdges, doPixelSort;
    ofxButton btnLoadA, btnLoadB;

    string pathA = "videoA.mp4";
    string pathB = "videoA.mp4";

	int width, height;
};
