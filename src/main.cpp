#include "ofMain.h"
#include "ofApp.h"

//--------------------------------------------------------------
int main( ){
	ofSetupOpenGL(640, 480, OF_WINDOW); // Force the window to match our processing engine size

	// This kicks off the running of my app
	ofRunApp(new ofApp());
}
