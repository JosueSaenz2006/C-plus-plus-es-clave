# Aplicaciones Android (compilaciones de depuración)

- app-arm64-v8a-debug.apk: instalar en teléfono Android ARM64 con depuración USB activada.
- app-x86_64-debug.apk: instalar en el emulador x86_64, como estelas_api36.
- No son aplicaciones release firmadas para una tienda.
- Desde esta carpeta, en un equipo con adb: adb install -r app-arm64-v8a-debug.apk
- Si la GPU del teléfono no expone OpenCL, se usa CPU; una prueba en emulador no valida el teléfono.

SHA-256:

    29f5301ee262f396a9ee05afe6c9ee67efe1f71ca106071fa9faec55bb598118  app-arm64-v8a-debug.apk
    e87fed680deb792c975bbc117daadb0462b8a2e8a5a63e1df31c63b044bf7c30  app-x86_64-debug.apk
