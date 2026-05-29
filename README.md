# livedatamosh0.2

A real-time video datamoshing and pixel sorting engine built with openFrameworks and OpenCV.

## Features
- **Simulated Datamoshing:** Uses Farneback Optical Flow to warp video buffers, simulating P-frame compression glitches.
- **Dual-Input Mixer:** Layer two video sources (Webcam, Video File, or Syphon) with a real-time cross-fade slider.
- **Pixel Sorting:** High-speed CPU-based pixel sorting with adjustable threshold and direction (Horizontal/Vertical).
- **Syphon Support:** Full integration for Syphon Client (input) and Syphon Server (output).
- **Pre-Mosh Effects:** Includes Threshold, Invert, Pixelate, Posterize, and Edge Detection.

## Controls

### Source Selection
- **`1`**: Cycle Input A (Webcam ➔ File ➔ Syphon)
- **`2`**: Cycle Input B (Webcam ➔ File ➔ Syphon)

### Effects & Glitch
- **`g`**: Toggle Datamosh (Motion Glitch)
- **`q`**: Reset Effect (None)
- **`w`**: Threshold Effect
- **`e`**: Invert Effect
- **`r`**: Pixelate Effect
- **`t`**: Posterize Effect
- **`y`**: Edge Detection Effect
- **`u`**: Pixel Sorting Effect
- **`f`**: Freeze Frame

### GUI Parameters
- **Mosh Strength:** Intensity of the motion-based warping.
- **Feedback:** Persistence of the visual trails/smearing.
- **Mix A/B:** Cross-fade between Input A and Input B.
- **Sort Threshold/Dir:** Controls for the Pixel Sorting engine.
- **Flow Controls:** Fine-tune the Optical Flow sensitivity (Levels, Window Size, etc.).

## Dependencies
- [openFrameworks v0.12.1+](https://openframeworks.cc/)
- [ofxCv](https://github.com/kylemcdonald/ofxCv)
- [ofxGui](https://github.com/openframeworks/ofxGui) (included in OF)
- [ofxSyphon](https://github.com/astellato/ofxSyphon)
- [ofxOpenCv](https://github.com/openframeworks/ofxOpenCv) (included in OF)

## Installation
1. Place this folder in `your_of_directory/apps/myApps/`.
2. Ensure the required addons are installed in your `addons/` folder.
3. Compile using the provided Makefile or Xcode project.
4. **Note:** On macOS, ensure `Syphon.framework` is included in the application bundle's `Frameworks` folder.
