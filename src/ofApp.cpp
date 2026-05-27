#include "ofApp.h"
#include "ofxCv.h"

using namespace ofxCv;
using namespace cv;

struct PixelBR {
    uint8_t r, g, b;
    float getBrightness() const {
        return 0.299f * r + 0.587f * g + 0.114f * b;
    }
};

void ofApp::setup() {
	ofSetFrameRate(60);
	width = 640; height = 480;
	ofAddListener(ofEvents().exit, this, &ofApp::exit);

	currentSourceA = SOURCE_WEBCAM;
	currentSourceB = SOURCE_FILE;
	
	setupVideoPlayers();
	
	syphonServer.setName("LiveDatamosh Output");
	syphonClient.setup();
	
	syphonFbo.allocate(width, height, GL_RGB);
	
	gui.setup();
	gui.add(guiMoshStrength.setup("Mosh Strength", 1.0, 0, 10));
	gui.add(guiFeedback.setup("Feedback", 0.9, 0, 1));
	gui.add(guiMix.setup("Mix A/B", 0.5, 0, 1));
	gui.add(guiEffectParam.setup("Effect Param", 0.5, 0, 1));
	gui.add(guiPixelate.setup("Pixelate Size", 8, 1, 64));
	gui.add(guiPosterize.setup("Posterize Levels", 4, 2, 32));
	
	gui.add(guiSortThreshold.setup("Sort Threshold", 0.5, 0, 1));
	gui.add(guiSortDirection.setup("Sort Dir (H/V)", 0, 0, 1));

	gui.add(guiLevels.setup("Flow Levels", 4, 1, 8));
	gui.add(guiWinsize.setup("Flow Window", 8, 4, 64));
	gui.add(guiIterations.setup("Flow Iterations", 2, 1, 8));
	gui.add(guiPolySigma.setup("Flow PolySigma", 1.5, 1.1, 2.0));
}

void ofApp::setupVideoPlayers() {
	videoGrabberA.setup(width, height);
	filePlayerA.load("videoA.mp4");
	filePlayerA.setLoopState(OF_LOOP_NORMAL);
	filePlayerA.play();
	
	filePlayerB.load("videoA.mp4"); 
	filePlayerB.setLoopState(OF_LOOP_NORMAL);
	filePlayerB.play();
}

void ofApp::pixelSort(cv::Mat& mat) {
    if (mat.empty() || mat.type() != CV_8UC3) return;

    float threshold = guiSortThreshold * 255.0f;
    bool horizontal = (guiSortDirection == 0);

    if (horizontal) {
        for (int y = 0; y < mat.rows; y++) {
            PixelBR* row = mat.ptr<PixelBR>(y);
            int x = 0;
            while (x < mat.cols) {
                // Find start of interval
                while (x < mat.cols && row[x].getBrightness() < threshold) x++;
                int start = x;
                // Find end of interval
                while (x < mat.cols && row[x].getBrightness() >= threshold) x++;
                int end = x;

                if (start < end) {
                    std::sort(row + start, row + end, [](const PixelBR& a, const PixelBR& b) {
                        return a.getBrightness() < b.getBrightness();
                    });
                }
            }
        }
    } else {
        // Vertical sorting is more complex because pixels are not contiguous
        for (int x = 0; x < mat.cols; x++) {
            std::vector<PixelBR> col(mat.rows);
            for (int y = 0; y < mat.rows; y++) col[y] = mat.at<PixelBR>(y, x);

            int y = 0;
            while (y < mat.rows) {
                while (y < mat.rows && col[y].getBrightness() < threshold) y++;
                int start = y;
                while (y < mat.rows && col[y].getBrightness() >= threshold) y++;
                int end = y;

                if (start < end) {
                    std::sort(col.begin() + start, col.begin() + end, [](const PixelBR& a, const PixelBR& b) {
                        return a.getBrightness() < b.getBrightness();
                    });
                }
            }
            for (int y = 0; y < mat.rows; y++) mat.at<PixelBR>(y, x) = col[y];
        }
    }
}

void ofApp::update() {
	if (currentSourceA == SOURCE_WEBCAM) videoGrabberA.update();
	else if (currentSourceA == SOURCE_FILE) filePlayerA.update();
	
	if (currentSourceB == SOURCE_WEBCAM) videoGrabberB.update();
	else if (currentSourceB == SOURCE_FILE) filePlayerB.update();

	if (isFrozen) return;
	
	processDatamosh();
}

void ofApp::processDatamosh() {
	ofPixels pixA, pixB;
	bool hasA = false, hasB = false;

	if (currentSourceA == SOURCE_WEBCAM && videoGrabberA.isInitialized()) {
		pixA = videoGrabberA.getPixels();
		hasA = pixA.isAllocated();
	} else if (currentSourceA == SOURCE_FILE && filePlayerA.isLoaded()) {
		pixA = filePlayerA.getPixels();
		hasA = pixA.isAllocated();
	} else if (currentSourceA == SOURCE_SYPHON && syphonClient.getWidth() > 0) {
		syphonFbo.begin(); ofClear(0, 255); syphonClient.draw(0, 0, syphonFbo.getWidth(), syphonFbo.getHeight()); syphonFbo.end();
		syphonFbo.readToPixels(syphonPixels);
		pixA = syphonPixels; hasA = pixA.isAllocated();
	}

	if (currentSourceB == SOURCE_WEBCAM && videoGrabberB.isInitialized()) {
		pixB = videoGrabberB.getPixels();
		hasB = pixB.isAllocated();
	} else if (currentSourceB == SOURCE_FILE && filePlayerB.isLoaded()) {
		pixB = filePlayerB.getPixels();
		hasB = pixB.isAllocated();
	} else if (currentSourceB == SOURCE_SYPHON && syphonClient.getWidth() > 0) {
		pixB = syphonPixels; hasB = pixB.isAllocated();
	}

	if (hasA || hasB) {
		cv::Mat matA, matB, currentFrame;
		if (hasA) matA = ofxCv::toCv(pixA);
		if (hasB) matB = ofxCv::toCv(pixB);

		if (!matA.empty() && !matB.empty()) {
			if (matA.size() != matB.size()) cv::resize(matB, matB, matA.size());
			cv::addWeighted(matA, 1.0 - (float)guiMix, matB, (float)guiMix, 0, currentFrame);
		} else if (!matA.empty()) matA.copyTo(currentFrame);
		else if (!matB.empty()) matB.copyTo(currentFrame);

		if (currentFrame.empty()) return;

		// Effects
		if (currentEffect == EFFECT_INVERT) {
			cv::bitwise_not(currentFrame, currentFrame);
		} else if (currentEffect == EFFECT_THRESHOLD) {
			cv::Mat grey;
			cv::cvtColor(currentFrame, grey, cv::COLOR_RGB2GRAY);
			cv::threshold(grey, grey, guiEffectParam * 255, 255, cv::THRESH_BINARY);
			cv::cvtColor(grey, currentFrame, cv::COLOR_GRAY2RGB);
		} else if (currentEffect == EFFECT_PIXELATE) {
			int pSize = guiPixelate;
			cv::Mat small;
			cv::resize(currentFrame, small, cv::Size(currentFrame.cols/pSize, currentFrame.rows/pSize), 0, 0, cv::INTER_LINEAR);
			cv::resize(small, currentFrame, currentFrame.size(), 0, 0, cv::INTER_NEAREST);
		} else if (currentEffect == EFFECT_POSTERIZE) {
			int levels = guiPosterize;
			currentFrame.convertTo(currentFrame, CV_32F, 1.0/255.0);
			currentFrame = currentFrame * levels;
			for(int i=0; i<currentFrame.rows*currentFrame.cols*currentFrame.channels(); i++) {
				((float*)currentFrame.data)[i] = floor(((float*)currentFrame.data)[i]);
			}
			currentFrame = currentFrame / levels;
			currentFrame.convertTo(currentFrame, CV_8U, 255.0);
		} else if (currentEffect == EFFECT_EDGES) {
			cv::Mat grey, edges;
			cv::cvtColor(currentFrame, grey, cv::COLOR_RGB2GRAY);
			cv::Canny(grey, edges, guiEffectParam * 100, guiEffectParam * 200);
			cv::cvtColor(edges, currentFrame, cv::COLOR_GRAY2RGB);
		} else if (currentEffect == EFFECT_PIXELSORT) {
            pixelSort(currentFrame);
        }
		
		if (isGlitching) {
			if (!prevFrame.empty() && prevFrame.size() == currentFrame.size()) {
				cv::Mat greyPrev, greyCurr;
				cv::cvtColor(prevFrame, greyPrev, cv::COLOR_RGB2GRAY);
				cv::cvtColor(currentFrame, greyCurr, cv::COLOR_RGB2GRAY);
				
				flow.setNumLevels(guiLevels);
				flow.setWindowSize(guiWinsize);
				flow.setNumIterations(guiIterations);
				flow.setPolySigma(guiPolySigma);
				
				flow.calcOpticalFlow(greyPrev, greyCurr);
				
				cv::Mat flowMat = flow.getFlow();
				cv::Mat mapX(currentFrame.size(), CV_32F);
				cv::Mat mapY(currentFrame.size(), CV_32F);
				
				float force = guiMoshStrength;
				for (int y = 0; y < mapX.rows; y++) {
					for (int x = 0; x < mapX.cols; x++) {
						cv::Vec2f f = flowMat.at<cv::Vec2f>(y, x);
						mapX.at<float>(y, x) = (float)x - f[0] * force;
						mapY.at<float>(y, x) = (float)y - f[1] * force;
					}
				}
				
				cv::Mat warped;
				if (accumulatedMat.size() == mapX.size()) {
					cv::remap(accumulatedMat, warped, mapX, mapY, cv::INTER_LINEAR);
					float feedback = guiFeedback;
					cv::addWeighted(warped, feedback, currentFrame, 1.0 - feedback, 0, accumulatedMat);
				} else {
					currentFrame.copyTo(accumulatedMat);
				}
			} else {
				currentFrame.copyTo(accumulatedMat);
			}
		} else {
			currentFrame.copyTo(accumulatedMat);
		}
		
		currentFrame.copyTo(prevFrame);

		if (!moshedTexture.isAllocated() || moshedTexture.getWidth() != accumulatedMat.cols || moshedTexture.getHeight() != accumulatedMat.rows) {
			moshedTexture.allocate(accumulatedMat.cols, accumulatedMat.rows, GL_RGB);
		}
		
		moshedTexture.loadData(accumulatedMat.ptr(), accumulatedMat.cols, accumulatedMat.rows, GL_RGB);
		syphonServer.publishTexture(&moshedTexture);
	}
}

void ofApp::draw() {
	ofClear(10, 10, 12);
	if(moshedTexture.isAllocated()) {
		moshedTexture.draw(0, 0, ofGetWidth(), ofGetHeight());
	}
	gui.draw();
	
	string sA = (currentSourceA == SOURCE_WEBCAM) ? "WEBCAM" : (currentSourceA == SOURCE_FILE ? "FILE" : "SYPHON");
	string sB = (currentSourceB == SOURCE_WEBCAM) ? "WEBCAM" : (currentSourceB == SOURCE_FILE ? "FILE" : "SYPHON");
	string eff = "";
	if(currentEffect == EFFECT_NONE) eff = "NONE";
	else if(currentEffect == EFFECT_THRESHOLD) eff = "THRESHOLD";
	else if(currentEffect == EFFECT_INVERT) eff = "INVERT";
	else if(currentEffect == EFFECT_PIXELATE) eff = "PIXELATE";
	else if(currentEffect == EFFECT_POSTERIZE) eff = "POSTERIZE";
	else if(currentEffect == EFFECT_EDGES) eff = "EDGES";
    else if(currentEffect == EFFECT_PIXELSORT) eff = "PIXEL SORT";

	ofDrawBitmapString("Input A: " + sA + " ('1') | Input B: " + sB + " ('2')", 20, ofGetHeight() - 100);
	ofDrawBitmapString("Current Effect: " + eff + " ('q-u')", 20, ofGetHeight() - 80);
	ofDrawBitmapString("Press 'g' to TOGGLE DATAMOSH", 20, ofGetHeight() - 60);
}

void ofApp::keyPressed(int key) {
	if(key == '1') { 
		if (currentSourceA == SOURCE_WEBCAM) currentSourceA = SOURCE_FILE;
		else if (currentSourceA == SOURCE_FILE) currentSourceA = SOURCE_SYPHON;
		else if (currentSourceA == SOURCE_SYPHON) currentSourceA = SOURCE_WEBCAM;
		updateSources(); 
	}
	if(key == '2') { 
		if (currentSourceB == SOURCE_WEBCAM) currentSourceB = SOURCE_FILE;
		else if (currentSourceB == SOURCE_FILE) currentSourceB = SOURCE_SYPHON;
		else if (currentSourceB == SOURCE_SYPHON) currentSourceB = SOURCE_WEBCAM;
		updateSources(); 
	}
	if(key == 'g') isGlitching = !isGlitching;
	if(key == 'f') isFrozen = !isFrozen;
	
	if(key == 'q') currentEffect = EFFECT_NONE;
	if(key == 'w') currentEffect = EFFECT_THRESHOLD;
	if(key == 'e') currentEffect = EFFECT_INVERT;
	if(key == 'r') currentEffect = EFFECT_PIXELATE;
	if(key == 't') currentEffect = EFFECT_POSTERIZE;
	if(key == 'y') currentEffect = EFFECT_EDGES;
    if(key == 'u') currentEffect = EFFECT_PIXELSORT;
}

void ofApp::keyReleased(int key) {}

void ofApp::exit(ofEventArgs &e) {
	gui.saveToFile("settings.xml");
	if(videoGrabberA.isInitialized()) videoGrabberA.close();
}

void ofApp::updateSources() {
	if (currentSourceA == SOURCE_WEBCAM && !videoGrabberA.isInitialized()) videoGrabberA.setup(width, height);
	if (currentSourceB == SOURCE_WEBCAM && !videoGrabberB.isInitialized()) videoGrabberB.setup(width, height);
	if (currentSourceA == SOURCE_FILE && !filePlayerA.isPlaying()) filePlayerA.play();
	if (currentSourceB == SOURCE_FILE && !filePlayerB.isPlaying()) filePlayerB.play();
	prevFrame.release();
	accumulatedMat.release();
}
