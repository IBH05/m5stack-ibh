# m5stack-ibh

Control multimedia BLE para M5StickC Plus2 (PlatformIO)
Aviso: este proyecto la interfaz grafica nueva aun no se ha probado.

1. Descomprime y abre la carpeta m5media en VS Code (File > Open Folder).
2. Conecta el stick por USB y pulsa "Upload and Monitor".
3. En Android, vincula por Bluetooth "M5 Media".

A: play/pausa (mantener: bajar volumen)
B: siguiente (mantener: subir volumen)
C: anterior (toque corto). Para encender, mantener 2 segundos.
Hora: escribe h18:30 en la consola serial y pulsa Enter.

## Compilar en GitHub
Pestana Actions > Compilar firmware > descargar "m5media" y descomprimir.
Grabar m5media.bin en la direccion 0x0 con https://espressif.github.io/esptool-js/
(Chrome o Edge en computadora).

## Pagina de instalacion
En Settings > Pages > Source elige "GitHub Actions" y vuelve a ejecutar el flujo.
