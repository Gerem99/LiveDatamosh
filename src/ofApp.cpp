#include "ofApp.h"
#include "ofxCv.h"

using namespace ofxCv;
using namespace cv;

struct PixelBR {
    uint8_t r, g, b;
    float getBrightness() const { return 0.299f * r + 0.587f * g + 0.114f * b; }
};

void ofApp::setup() {
	ofSetFrameRate(60);
	width = 640; height = 480;
	ofAddListener(ofEvents().exit, this, &ofApp::exit);

	currentSourceA = SOURCE_WEBCAM;
	currentSourceB = SOURCE_FILE;
    
    cameraDevices = videoGrabberA.listDevices();
    for (size_t i = 0; i < cameraDevices.size(); i++) {
        if (cameraDevices[i].deviceName.find("Microsoft LifeCam Studio") != std::string::npos) {
            cameraIdxA = i;
            break;
        }
    }
    videoGrabberA.setDeviceID(cameraDevices[cameraIdxA].id);
	
	setupVideoPlayers();
	
	syphonServer.setName("livedatamosh0.2 Output");
	syphonDirectory.setup();
	syphonFbo.allocate(width, height, GL_RGB);

    // Setup GUI
    gui.setup("livedatamosh0.2 Settings");
    gui.add(doMosh.setup("DATAMOSH (g)", false));
    gui.add(moshStrength.setup("Mosh Strength", 1.0, 0, 10));
    gui.add(feedback.setup("Feedback", 0.9, 0, 1));
    gui.add(mixAB.setup("Mix A/B", 0.5, 0, 1));
    
    gui.add(doInvert.setup("Invert", false));
    gui.add(doThreshold.setup("Threshold", false));
    gui.add(doPixelate.setup("Pixelate", false));
    gui.add(doPosterize.setup("Posterize", false));
    gui.add(doEdges.setup("Edges", false));
    gui.add(doPixelSort.setup("Pixel Sort", false));
    gui.add(doCellSort.setup("Cell Sort", false));
    gui.add(doFeedback.setup("Feedback", false)); // GUI for feedback
    gui.add(feedbackAmount.setup("Feedback Amount", 0.5, 0, 1));
    gui.add(blockSize.setup("Block Size", 16, 4, 128));
    gui.add(sortIntensity.setup("Sort Intensity", 0.5, 0, 1));
    gui.add(contrastThreshold.setup("Contrast Threshold", 0.5, 0, 1));
    
    gui.add(effectParam.setup("Param (Thresh/Edge)", 0.5, 0, 1));
    gui.add(pixelateSize.setup("Pixelate Size", 8, 1, 64));
    gui.add(posterizeLevels.setup("Posterize Levels", 4, 2, 32));
    gui.add(sortThreshold.setup("Sort Threshold", 0.5, 0, 1));
    gui.add(sortDir.setup("Sort Dir (0-360)", 0, 0, 360));

    gui.add(btnLoadA.setup("Load Video A"));
    gui.add(btnLoadB.setup("Load Video B"));

    btnLoadA.addListener(this, &ofApp::loadVideoA);
    btnLoadB.addListener(this, &ofApp::loadVideoB);
}

void ofApp::setupVideoPlayers() {
	videoGrabberA.setup(width, height);
	filePlayerA.load("videoA.mp4");
	filePlayerA.setLoopState(OF_LOOP_NORMAL);
	filePlayerA.setVolume(0.0f); // Mute
	filePlayerA.play();
	
	filePlayerB.load("videoA.mp4"); 
	filePlayerB.setLoopState(OF_LOOP_NORMAL);
	filePlayerB.setVolume(0.0f); // Mute
	filePlayerB.play();
}

void ofApp::loadVideoA() {
    auto res = ofSystemLoadDialog("Select Video A", false);
    if(res.bSuccess) {
        pathA = res.getPath();
        currentSourceA = SOURCE_FILE;
        filePlayerA.load(pathA);
        filePlayerA.setVolume(0.0f); // Mute
        filePlayerA.play();
        updateSources();
    }
}

void ofApp::loadVideoB() {
    auto res = ofSystemLoadDialog("Select Video B", false);
    if(res.bSuccess) {
        pathB = res.getPath();
        currentSourceB = SOURCE_FILE;
        filePlayerB.load(pathB);
        filePlayerB.setVolume(0.0f); // Mute
        filePlayerB.play();
        updateSources();
    }
}

void ofApp::pixelSort(cv::Mat& mat) {
    if (mat.empty() || mat.type() != CV_8UC3) return;
    float threshold = sortThreshold * 255.0f;
    
    // Map 0-360 to a direction. < 45 or > 315 is horizontal, 45-135 is vertical
    float angle = sortDir;
    bool horizontal = (angle < 45.0f || angle > 315.0f || (angle > 135.0f && angle < 225.0f));
    
    if (horizontal) {
        for (int y = 0; y < mat.rows; y++) {
            PixelBR* row = mat.ptr<PixelBR>(y);
            int x = 0;
            while (x < mat.cols) {
                while (x < mat.cols && row[x].getBrightness() < threshold) x++;
                int start = x;
                while (x < mat.cols && row[x].getBrightness() >= threshold) x++;
                int end = x;
                if (start < end) std::sort(row + start, row + end, [](const PixelBR& a, const PixelBR& b) { return a.getBrightness() < b.getBrightness(); });
            }
        }
    } else {
        for (int x = 0; x < mat.cols; x++) {
            std::vector<PixelBR> col(mat.rows);
            for (int y = 0; y < mat.rows; y++) col[y] = mat.at<PixelBR>(y, x);
            int y = 0;
            while (y < mat.rows) {
                while (y < mat.rows && col[y].getBrightness() < threshold) y++;
                int start = y;
                while (y < mat.rows && col[y].getBrightness() >= threshold) y++;
                int end = y;
                if (start < end) std::sort(col.begin() + start, col.begin() + end, [](const PixelBR& a, const PixelBR& b) { return a.getBrightness() < b.getBrightness(); });
            }
            for (int y = 0; y < mat.rows; y++) mat.at<PixelBR>(y, x) = col[y];
        }
    }
}

void ofApp::cellSort(cv::Mat& mat) {
    if (mat.empty() || mat.type() != CV_8UC3) return;
    
    float intensity = sortIntensity;
    float contrastThresholdVal = contrastThreshold * 255.0f;
    float angle = ofDegToRad(sortDir);
    
    // Calculate block dimensions based on angle
    int bWidth = blockSize;
    int bHeight = blockSize / 4; // Long, thin blocks
    
    bool horizontal = (angle < PI/4.0f || angle > 3*PI/4.0f);
    int curW = horizontal ? bWidth : bHeight;
    int curH = horizontal ? bHeight : bWidth;

    for (int y = 0; y < mat.rows; y += curH) {
        for (int x = 0; x < mat.cols; x += curW) {
            cv::Rect roi(x, y, std::min(curW, mat.cols - x), std::min(curH, mat.rows - y));
            cv::Mat block = mat(roi);
            
            if (ofRandom(1.0) < intensity) {
                std::vector<PixelBR> pixels;
                float minB = 255, maxB = 0;
                for(int i=0; i<block.rows; i++) {
                    for(int j=0; j<block.cols; j++) {
                        cv::Vec3b p = block.at<cv::Vec3b>(i, j);
                        PixelBR pb = {p[2], p[1], p[0]};
                        pixels.push_back(pb);
                        float b = pb.getBrightness();
                        if (b < minB) minB = b;
                        if (b > maxB) maxB = b;
                    }
                }
                
                // Contrast check for noisy effect
                if ((maxB - minB) > contrastThresholdVal) {
                    // High contrast -> Noisy shuffle
                    for (int i = pixels.size() - 1; i > 0; --i) {
                        int j = (int)ofRandom(0, i + 1);
                        std::swap(pixels[i], pixels[j]);
                    }
                } else {
                    // Low/Normal contrast -> Sort
                    std::sort(pixels.begin(), pixels.end(), [](const PixelBR& a, const PixelBR& b) {
                        return a.getBrightness() < b.getBrightness();
                    });
                }
                
                // Put back
                int idx = 0;
                for(int i=0; i<block.rows; i++) {
                    for(int j=0; j<block.cols; j++) {
                        block.at<cv::Vec3b>(i, j) = cv::Vec3b(pixels[idx].b, pixels[idx].g, pixels[idx].r);
                        idx++;
                    }
                }
            }
        }
    }
}

void ofApp::processFeedback(cv::Mat& mat) {
    if (historyBuffer.size() < 3) {
        historyBuffer.push_back(mat.clone());
        return;
    }
    // Blend with history
    cv::addWeighted(mat, 1.0 - feedbackAmount, historyBuffer.back(), feedbackAmount, 0, mat);
    // Update history
    historyBuffer.erase(historyBuffer.begin());
    historyBuffer.push_back(mat.clone());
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

	if (currentSourceA == SOURCE_WEBCAM && videoGrabberA.isInitialized()) { pixA = videoGrabberA.getPixels(); hasA = pixA.isAllocated(); }
	else if (currentSourceA == SOURCE_FILE && filePlayerA.isLoaded()) { pixA = filePlayerA.getPixels(); hasA = pixA.isAllocated(); }
	else if (currentSourceA == SOURCE_SYPHON) {
        if(syphonDirectory.size() > 0) {
            auto& desc = syphonDirectory.getDescription(syphonSourceIndex % syphonDirectory.size());
            syphonClient.set(desc);
            if (syphonClient.getWidth() > 0) {
                syphonFbo.begin(); ofClear(0, 0, 0, 255); syphonClient.draw(0, 0, syphonFbo.getWidth(), syphonFbo.getHeight()); syphonFbo.end();
                syphonFbo.readToPixels(syphonPixels); pixA = syphonPixels; hasA = pixA.isAllocated();
            }
        }
	}

	if (currentSourceB == SOURCE_WEBCAM && videoGrabberB.isInitialized()) { pixB = videoGrabberB.getPixels(); hasB = pixB.isAllocated(); }
	else if (currentSourceB == SOURCE_FILE && filePlayerB.isLoaded()) { pixB = filePlayerB.getPixels(); hasB = pixB.isAllocated(); }
	else if (currentSourceB == SOURCE_SYPHON) {
        if(syphonDirectory.size() > 0) {
            auto& desc = syphonDirectory.getDescription(syphonSourceIndex % syphonDirectory.size());
            syphonClient.set(desc);
            if (syphonClient.getWidth() > 0) {
                syphonFbo.begin(); ofClear(0, 0, 0, 255); syphonClient.draw(0, 0, syphonFbo.getWidth(), syphonFbo.getHeight()); syphonFbo.end();
                syphonFbo.readToPixels(syphonPixels); pixB = pixB; hasB = pixB.isAllocated();
            }
        }
    }

	if (hasA || hasB) {
		cv::Mat matA, matB, currentFrame;
		if (hasA) matA = ofxCv::toCv(pixA).clone(); // Use clone for safety
		if (hasB) matB = ofxCv::toCv(pixB).clone();

		if (!matA.empty() && !matB.empty()) {
			if (matA.size() != cv::Size(width, height)) cv::resize(matA, matA, cv::Size(width, height));
			if (matB.size() != cv::Size(width, height)) cv::resize(matB, matB, cv::Size(width, height));
			cv::addWeighted(matA, 1.0 - (float)mixAB, matB, (float)mixAB, 0, currentFrame);
		} else if (!matA.empty()) {
			if (matA.size() != cv::Size(width, height)) cv::resize(matA, matA, cv::Size(width, height));
			matA.copyTo(currentFrame);
		} else if (!matB.empty()) {
			if (matB.size() != cv::Size(width, height)) cv::resize(matB, matB, cv::Size(width, height));
			matB.copyTo(currentFrame);
		}

		if (currentFrame.empty()) return;

		// Stacked Effects
		if (doInvert) cv::bitwise_not(currentFrame, currentFrame);
		if (doThreshold) {
			cv::Mat grey; cv::cvtColor(currentFrame, grey, cv::COLOR_RGB2GRAY);
			cv::threshold(grey, grey, effectParam * 255, 255, cv::THRESH_BINARY);
			cv::cvtColor(grey, currentFrame, cv::COLOR_GRAY2RGB);
		}
		if (doPixelate) {
			int pSize = pixelateSize;
			cv::Mat small; cv::resize(currentFrame, small, cv::Size(max(1,currentFrame.cols/pSize), max(1,currentFrame.rows/pSize)), 0, 0, cv::INTER_LINEAR);
			cv::resize(small, currentFrame, currentFrame.size(), 0, 0, cv::INTER_NEAREST);
		}
		if (doPosterize) {
			int levels = posterizeLevels;
			currentFrame.convertTo(currentFrame, CV_32F, 1.0/255.0);
			currentFrame = currentFrame * levels;
			for(int i=0; i<currentFrame.rows*currentFrame.cols*currentFrame.channels(); i++) { ((float*)currentFrame.data)[i] = floor(((float*)currentFrame.data)[i]); }
			currentFrame = currentFrame / levels;
			currentFrame.convertTo(currentFrame, CV_8U, 255.0);
		}
		if (doEdges) {
			cv::Mat grey, edges; cv::cvtColor(currentFrame, grey, cv::COLOR_RGB2GRAY);
			cv::Canny(grey, edges, effectParam * 100, effectParam * 200);
			cv::cvtColor(edges, currentFrame, cv::COLOR_GRAY2RGB);
		}
		if (doPixelSort) pixelSort(currentFrame);
		if (doCellSort) cellSort(currentFrame);
        if (doFeedback) processFeedback(currentFrame);
		
		if (doMosh) {
			if (!prevFrame.empty() && prevFrame.size() == currentFrame.size()) {
				cv::Mat greyPrev, greyCurr;
				cv::cvtColor(prevFrame, greyPrev, cv::COLOR_RGB2GRAY);
				cv::cvtColor(currentFrame, greyCurr, cv::COLOR_RGB2GRAY);
				flow.calcOpticalFlow(greyPrev, greyCurr);
				cv::Mat flowMat = flow.getFlow();
				cv::Mat mapX(currentFrame.size(), CV_32F), mapY(currentFrame.size(), CV_32F);
				float force = moshStrength;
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
					float fb = feedback;
					cv::addWeighted(warped, fb, currentFrame, 1.0 - fb, 0, accumulatedMat);
				} else currentFrame.copyTo(accumulatedMat);
			} else currentFrame.copyTo(accumulatedMat);
		} else currentFrame.copyTo(accumulatedMat);
		
		currentFrame.copyTo(prevFrame);
		if (!moshedTexture.isAllocated() || moshedTexture.getWidth() != accumulatedMat.cols || moshedTexture.getHeight() != accumulatedMat.rows) {
			moshedTexture.allocate(accumulatedMat.cols, accumulatedMat.rows, GL_RGB);
		}
		moshedTexture.loadData(accumulatedMat.ptr(), accumulatedMat.cols, accumulatedMat.rows, GL_RGB);
		syphonServer.publishTexture(&moshedTexture);
	}
}

void ofApp::draw() {
	ofClear(10, 10, 10, 255);
    
    // Draw Output
	if(moshedTexture.isAllocated()) {
        float drawW = ofGetWidth() - 320;
        float drawH = (drawW / moshedTexture.getWidth()) * moshedTexture.getHeight();
        if(drawH > ofGetHeight()) {
            drawH = ofGetHeight();
            drawW = (drawH / moshedTexture.getHeight()) * moshedTexture.getWidth();
        }
        moshedTexture.draw(320, 0, drawW, drawH);
    }
	
    // Draw UI
    gui.draw();

	string sA = (currentSourceA == SOURCE_WEBCAM) ? "WEBCAM" : (currentSourceA == SOURCE_FILE ? "FILE" : "SYPHON");
	string sB = (currentSourceB == SOURCE_WEBCAM) ? "WEBCAM" : (currentSourceB == SOURCE_FILE ? "FILE" : "SYPHON");
	ofDrawBitmapString("Input A: " + sA + " ('1') | Input B: " + sB + " ('2')", 20, ofGetHeight() - 40);
	ofDrawBitmapString("Press 'f' to FREEZE", 20, ofGetHeight() - 20);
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
	if(key == 'g') doMosh = !doMosh;
	if(key == 's') syphonSourceIndex++;
	if(key == 'f') isFrozen = !isFrozen;
}

void ofApp::exit(ofEventArgs &e) {
	if(videoGrabberA.isInitialized()) videoGrabberA.close();
    if(videoGrabberB.isInitialized()) videoGrabberB.close();
}

void ofApp::updateSources() {
    // Explicitly stop mosh to avoid size mismatch crashes during re-init
    // doMosh = false; // Optional: let's try keeping it on but forcing reset
    
	if (currentSourceA == SOURCE_WEBCAM && !videoGrabberA.isInitialized()) videoGrabberA.setup(width, height);
	if (currentSourceB == SOURCE_WEBCAM && !videoGrabberB.isInitialized()) videoGrabberB.setup(width, height);
	if (currentSourceA == SOURCE_FILE && !filePlayerA.isPlaying()) filePlayerA.play();
	if (currentSourceB == SOURCE_FILE && !filePlayerB.isPlaying()) filePlayerB.play();
	
    // Crucial: release matrices so processDatamosh re-copies them with new size
	prevFrame.release();
	accumulatedMat.release();
}
