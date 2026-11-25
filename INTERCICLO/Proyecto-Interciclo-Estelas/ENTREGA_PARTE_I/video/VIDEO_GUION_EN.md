# Video-blog script (English) — Integrative Project, Part I

> Spanish study translation: [VIDEO_GUION_ES.md](VIDEO_GUION_ES.md) · Index: [README.md](../README.md)

**Duration.** The guide does not set a mandatory length. The narration below runs to about 1,050 words, roughly 8 minutes at a calm pace (about 130 words per minute). Cut or extend after checking with the professor.

**Visual markers.**
- **[EXISTING]** footage already exists and can be used as is.
- **[RECORD]** footage must be recorded live with OBS or `adb shell screenrecord`.
- **[OPTIONAL: PHONE]** a screen recording of the physical phone (Samsung Galaxy A56). The phone has been measured, but its screen has not been recorded; recording it is optional, with no faces on screen. Emulator footage stands in for it only with the label "Android emulator".

---

## 1. Opening and problem

**Visuals:**
- Title card.
- [EXISTING] `resultados/etapa1_original_referencia_boceto_t100.png`.

**Narration:**

Hi! This is our integrative project for Computer Vision at Universidad Politécnica Salesiana. Our goal was to create our own real-time video effect: every frame becomes a pencil sketch, and the sketches of the last frames stay behind the moving subject as fading copies — a "sketch trail".

The project had three engineering challenges. First, the effect is expensive: several non-linear filters and a large convolution per frame. Second, the same algorithm had to run on a desktop and on an Android phone. Third, we had to prove, with honest measurements, when the GPU really helps.

## 2. The effect, step by step

**Visuals:**
- [EXISTING] `resultados/etapa1_filtros_sin_con.png`.
- [RECORD] the desktop debug window showing each filter.

**Narration:**

Let me show you the pipeline. We convert the frame to gray, and then we apply four filters we studied in class.

CLAHE equalizes contrast locally, so the strokes do not depend on the lighting. The median filter removes impulse noise. The bilateral filter smooths textures but keeps strong edges, because it weights neighbors by distance and also by intensity similarity. After our own edge kernel, a morphological dilation makes the pencil line thicker.

Every filter has a slider, and setting it to its minimum switches it off, so we can show what each one contributes.

## 3. The math of our kernel and the trail

**Visuals:**
- [EXISTING] `resultados/etapa1_kernel_dog_k11.png`.
- Equations on screen: DoG kernel, stroke ramp, trail sum.

**Narration:**

Our own filter is a difference of Gaussians: a narrow Gaussian minus a wide one, each normalized to sum one. The wide sigma is k minus one over six, so three sigmas fill the k-by-k window, and the narrow sigma is the wide one divided by 1.6. With that ratio, the difference of Gaussians approximates the Laplacian of Gaussian, as Marr and Hildreth showed.

Two properties matter. The kernel sums to zero, so a flat region gives exactly zero response and no stroke. And on the dark side of an edge the response is negative, so that is where we draw.

The stroke darkness is D equals the minimum of 255 and fifty times the maximum of zero and minus E minus tau, where tau is a threshold. We also added a kernel weight, g. Since convolution is linear, scaling the kernel by g scales the response by g, so the effective threshold becomes tau over g. With g equal to one we get exactly our original sketch, and our test T45 checks that bit by bit.

Finally, the trail is a weighted sum of N sketches spaced delta frames apart. The weights add up to one, so the background never gets darker.

## 4. CPU versus OpenCL

**Visuals:**
- [RECORD] the desktop app: switch the OpenCL slider, push the DoG kernel size to 31 and the bilateral diameter to 25, then press `b`.
- [EXISTING] `resultados/etapa2/grafica_fps_por_resolucion.png`, `grafica_carga_kernel_bilateral.png`, `grafica_uso_gpu_benchmark.png`.

**Narration:**

We wrote the effect only once, as a C++ template. Compiled with `cv::Mat`, it runs on the CPU. Compiled with `cv::UMat`, OpenCV's Transparent API runs each function as an OpenCL kernel on the GPU.

There is one detail people often miss: OpenCL calls are asynchronous. A `UMat` function only queues work and returns. So before reading the clock we call `cv::ocl::finish`, and we time upload, kernel and download separately.

On an RTX 3060 laptop GPU, at 640 by 480, the CPU needs about 9.6 milliseconds per frame, and OpenCL needs 1.43, transfers included. That is 6.7 times faster. At 1280 by 720 it is 8.6 times faster. When I push the kernel to 31 and the bilateral to 25, the CPU slows to 26 milliseconds, while OpenCL stays under 2 milliseconds: that is 14 times faster.

We compare against the fastest CPU configuration, because Intel IPP runs the bilateral filter on a single thread here and would make the CPU look slower than it is.

To show the GPU is really working, nvidia-smi reports about 53 percent GPU usage and 146 megabytes of GPU memory for our process in OpenCL mode, and nothing in CPU mode.

## 5. 3D view with VTK

**Visuals:**
- [EXISTING] `resultados/etapa3/vista3d_prisma_pantalla.mp4`.
- [RECORD] live rotation of the prism with the mouse, launched with PRIME.

**Narration:**

On the desktop, the result is not shown in a flat window. With OpenCV's `viz` module, which is built on VTK, every processed frame becomes the texture of a plane or of a rotating prism.

Each face has its own rotation and translation. The camera follows the pinhole model: the focal length is half the image height over the tangent of fifteen degrees, and a texture pixel u maps to the coordinate u plus one half, over the width.

We verified this geometry: we projected the corners with our own camera matrix and compared them with the real render. The error was under two and a half pixels.

One practical finding: on this laptop the VTK window is drawn by the Intel GPU by default, and the NVIDIA GPU drops to a low-power state. With PRIME render offload, the NVIDIA card both processes and draws, and we go from 25 to 72 real frames per second.

## 6. Android app

**Visuals:**
- [EXISTING] `resultados/app_eco_boceto/emulador/01_principal_vertical.png` and `03_panel_avanzado_vertical.png`: the Eco Boceto interface on the Android emulator. Keep the label "Android emulator · no OpenCL".
- [EXISTING] `resultados/app_eco_boceto/movimiento/secuencia_sintetica_estelas.mp4`: trails with 1, 5 and 9 layers on a synthetic test sequence processed by the app's native layer. Keep the label "Synthetic test sequence · not a camera".
- [OPTIONAL: PHONE] a screen recording of Eco Boceto on the Samsung Galaxy A56, with no faces on screen. Until it exists, the shots above stay with their emulator labels. If phone footage is used, change the last sentence of the narration.

**Narration:**

We also built a native Android app: Eco Boceto. It opens into the effect: one switch compares the original with the trails, a slider sets how many trails appear, and a button swaps the rear and front cameras. A red badge, "EN DIRECTO" or live, appears only while frames are processed.

Each frame goes through JNI to the same C++ code as the desktop; we did not rewrite the algorithm in Java. An advanced panel keeps every technical option.

On the Galaxy A56, the stable APK ran on the CPU and reached about 30 displayed frames per second. Its OpenCV build omitted OpenCL. We rebuilt OpenCV with OpenCL and verified all 256 kernel results on the Xclipse 540. The clips are from the emulator and a synthetic sequence.

## 7. Results, limitations and conclusions

**Visuals:**
- [EXISTING] `resultados/etapa2/grafica_memoria_por_modo.png`, `resultados/etapa3/grafica_latencia_con_y_sin_vtk.png`.
- Test summary on screen.

**Narration:**

To sum up: our effect combines our own DoG kernel with four classic filters and a temporal trail. Thanks to the Transparent API, one implementation runs on the CPU and on the GPU, with equivalent output. And OpenCL was between 6.7 and 14 times faster than the best CPU.

We also learned that speed-ups depend on conditions. Transfers, GPU power states and the choice of CPU baseline can change the result from 1 to 14 times.

The stable version passed 45 desktop tests and 31 Android emulator tests. The initial experimental run covered 13 tests on the phone. In eight controlled phone comparisons, OpenCL sped up the heavy bilateral workload by up to 2.36 times at 720p. The CPU was faster in six cases and stays the default.

Finally, we used an AI coding assistant, Claude Code, during development. We declare it in our report, we verified everything with tests, and we are responsible for explaining every line. Thank you for watching!

---

## Recording checklist

| Shot | Source | Status |
|---|---|---|
| Filters on and off, desktop | `vision.bin` with a webcam or video file + OBS | [RECORD] (needs a webcam for a live scene; a video file works otherwise) |
| CPU versus OpenCL, saturation, key `b`, `nvidia-smi` | `vision.bin --opencl` with PRIME + a second terminal | [RECORD] |
| VTK prism rotating | `vision.bin --objeto prisma --giro 30` with PRIME | [EXISTING] `vista3d_prisma_pantalla.mp4`; better re-record live |
| Android on the phone (Samsung Galaxy A56) | `adb shell screenrecord /sdcard/demo.mp4` | [OPTIONAL: PHONE]: measured, not recorded; no faces |
| Graphs and tables | `resultados/etapa2/*.png`, `resultados/etapa3/*.png` | [EXISTING] |
