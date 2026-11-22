# Aplicaciones Android (compilaciones de depuración)

- app-arm64-v8a-debug.apk: instalar en teléfono Android ARM64 con depuración USB activada.
- app-x86_64-debug.apk: instalar en el emulador x86_64, como estelas_api36.
- No son aplicaciones release firmadas para una tienda.
- Desde esta carpeta, en un equipo con adb: adb install -r app-arm64-v8a-debug.apk
- Si la GPU del teléfono no expone OpenCL, se usa CPU; una prueba en emulador no valida el teléfono.

SHA-256:

    9edcaae8625619d87241ad807884c71bf050f7e71214d55f01d0c5de78cf128c  app-arm64-v8a-debug.apk
    a66a1ebf303d5c1994be73767380c6c463fea9a3de645bf6542fdd4c8daeb66e  app-x86_64-debug.apk
