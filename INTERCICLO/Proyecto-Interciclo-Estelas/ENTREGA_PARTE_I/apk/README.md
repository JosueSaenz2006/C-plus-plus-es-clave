# Aplicaciones Android (compilaciones de depuración)

- Paquete: `ups.giiata.estelas` · Versión: `1.3-eco-boceto` (`versionCode` 4) · Permiso único: `CAMERA` · Firma de depuración válida.
- app-arm64-v8a-debug.apk (27 716 802 bytes): instalar en teléfono Android ARM64 con depuración USB activada (probado en Samsung Galaxy A56, solo CPU).
- app-x86_64-debug.apk (63 535 673 bytes): instalar únicamente en el emulador x86_64, como estelas_api36.
- No son aplicaciones release firmadas para una tienda.
- Desde esta carpeta, en un equipo con adb: adb install -r app-arm64-v8a-debug.apk
- Si la GPU del teléfono no expone OpenCL utilizable a OpenCV, se usa CPU; una prueba en emulador no valida el teléfono.

SHA-256:

    78abac0d1c3a57814de7271ee2fd3509d19985f733d8ae90b74609d112f0fc6d  app-arm64-v8a-debug.apk
    16fe20f2867e6b534db9dfd5921be3f0405097a2b71ed1854d0750369e4eb68e  app-x86_64-debug.apk
