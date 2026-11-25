# Eco Boceto 1.3 en el Samsung Galaxy A56: cambio de cámara

Sesión del 24 de noviembre de 2026, con el mismo teléfono y el mismo alcance que la 1.2 (ver `../telefono_fisico/README.md`).

**Sin imágenes:** no se tomaron capturas ni grabaciones, para no registrar a la persona con la cámara frontal. Todas las cifras salen del registro por segundo de la app, que en la 1.3 anota la cámara usada.

**APK:** `app-arm64-v8a-debug.apk`, versión `1.3-eco-boceto`.
- SHA-256 `72f4dfd87c59fb0d796d4c36b2c3b1204cc6cb1b12615a911d34ae99423cb15d`.
- Único permiso: `CAMERA`. Solo arm64-v8a. Firmado con la clave de depuración de este equipo.
- Se instaló encima de la 1.2; el permiso de cámara se conservó.

## Cambio de cámara

| Prueba | Resultado |
|---|---|
| Abre con la trasera | EN DIRECTO ✓; el botón de cámara aparece porque el teléfono tiene las dos |
| Trasera → frontal | EN DIRECTO a los 4 s |
| Frontal → trasera | EN DIRECTO ✓ |
| 10 cambios seguidos | EN DIRECTO tras 10 de 10 |
| Memoria del proceso (PSS) | 210,4 MB antes de los 10 cambios y 202,5 MB después: no se acumula |
| Estabilidad | Proceso vivo; 0 cierres de Eco Boceto en el registro de fallos |
| Original / Eco Boceto | Funciona con las dos cámaras |

## FPS y latencia por cámara

**Fuente:** `registro_20261124_191811.csv`, 208 filas. Hubo 15 cambios de cámara, y se descartaron los 3 primeros segundos después de cada uno.

| Cámara | Segundos válidos | FPS en pantalla | Nativo | Extremo a extremo | RAM | CPU del proceso |
|---|---|---|---|---|---|---|
| Trasera | 64 | 29,4 | 20,1 ms | 29,9 ms | 241 MB | 225 % de un núcleo |
| Frontal | 98 | 23,8 | 22,8 ms | 33,0 ms | 232 MB | 203 % de un núcleo |

**Lectura:**
- con las dos cámaras se procesa en la CPU a 480×640 y el estado térmico fue «ninguno»;
- la RAM estuvo entre 211 y 264 MB;
- el tiempo nativo es parecido en ambas: la frontal entrega menos fotogramas. Que la causa sea el sensor o la iluminación es una hipótesis, no está medido.

## Comprobaciones visuales del estudiante

**Cómo:** el 24/11/2026, a simple vista, sin grabación ni capturas de su imagen, con esta 1.3, anterior a las correcciones finales.

**Resultado:** las cuatro fueron satisfactorias.
- **Espejo de la frontal:** correcto.
- **Estelas:** siguen el movimiento de los brazos con las dos cámaras.
- **Orientación:** vertical y horizontal se ven bien con las dos cámaras.
- **Ícono de ajustes:** se ve y responde.

## Versión final de la 1.3 (recuperación de la cámara y barra superior corregida)

**APK:** `app-arm64-v8a-debug.apk`, `1.3-eco-boceto`, 27 716 802 bytes.
- SHA-256 `78abac0d1c3a57814de7271ee2fd3509d19985f733d8ae90b74609d112f0fc6d`.
- Único permiso: `CAMERA`. Solo arm64-v8a. Firma de depuración válida.
- Se instaló encima de la anterior, solo para el usuario principal. El permiso de cámara se conservó.

**Cómo se comprobó:** sin imágenes, solo con la estructura de la interfaz de la app (`uiautomator`, filtrada a Eco Boceto) y su registro. El teléfono estaba en horizontal.

| Prueba | Resultado |
|---|---|
| Barra superior, en horizontal | Ayuda, ajustes, indicador «24 FPS · CPU», cámara y ↺, enteros dentro de los 2340 px de ancho |
| 4 cambios de cámara | EN DIRECTO a los 2,4 s cada vez, y seguía encendido 10 s después (más que la espera de 8 s de la vigilancia). Sin aviso de cámara |
| Sin recuperaciones falsas | `registro_20261124_195314.csv` muestra solo los cuatro cambios manuales: trasera 33 s → frontal 37 → trasera 20 → frontal 21 → trasera 44 |
| Al terminar | Eco Boceto detenido (`force-stop`), sin proceso en el teléfono |

**Rendimiento de esta comprobación breve** (155 s, 640×480 en horizontal, CPU):

| Cámara | FPS | Nativo | Extremo a extremo | RAM | Estado térmico |
|---|---|---|---|---|---|
| Trasera | 24,1 | 22,2 ms | 31,6 ms | 231 MB | ninguno |
| Frontal | 23,8 | 24,7 ms | 34,4 ms | 240 MB | ninguno |

La escena, la luz y la orientación son distintas de las de la sesión de arriba, y la sesión fue corta. Por eso no se comparan: la diferencia en la trasera (24,1 frente a 29,4 FPS) no está explicada por una medición.

**Lo que no se pudo probar en el teléfono:**
- **Un fallo real de cámara:** provocarlo habría requerido otras apps. La recuperación se probó en el emulador, simulando la avería.
- **La barra superior en vertical:** se comprobó en el emulador. En el teléfono queda para que el estudiante lo mire.
