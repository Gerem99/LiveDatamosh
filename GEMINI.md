# LiveDatamosh - Project Instructions

## Build Requirements
This project depends on `ofxSyphon`. Due to a manual configuration:
- The addon `ofxSyphon` must be correctly named in the `addons/` folder.
- **Manual Step:** After building via Makefile, `Syphon.framework` must be manually copied into the `.app` bundle:
  ```bash
  mkdir -p bin/LiveDatamosh.app/Contents/Frameworks
  cp -R path/to/Syphon.framework bin/LiveDatamosh.app/Contents/Frameworks/
  xattr -rc bin/LiveDatamosh.app
  ```

## Optimizations
- **Resolution Independence:** The application canvas scales to the window size.
- **GPU Resizing:** Syphon inputs are resized on the GPU within the FBO draw phase to save CPU cycles.
- **OpenCV Pipeline:** Optimized to avoid redundant image cloning.

## Git Workflow
- Keep `DerivedData/` and `obj/` ignored.
- The `LiveDatamosh.xcodeproj` is tracked for Xcode compatibility.
