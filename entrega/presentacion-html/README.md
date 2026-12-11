# Presentación web de DibujitOS

Deck HTML 16:9 construido con React, Tailwind CSS y Vite a partir del PPTX
original de la presentación (conservado en el historial de Git).

El texto, las tablas, las capturas y las notas del presentador se conservan
literalmente. La intervención es visual: tipografía, jerarquía, color y
navegación. El contenido vive en `src/content.json` y se puede auditar contra el
PPTX original con `scripts/verify-content.py` (requiere `python-pptx`).

## Desarrollo

```sh
npm install
npm run dev
```

## Build autocontenido

```sh
npm run build
```

Genera `dist/index.html`: un único archivo con JavaScript, CSS, fuentes e
imágenes embebidas. La copia entregable se coloca en
`../documentos/presentacion.html`; el PDF final de 20 diapositivas está en
`../documentos/presentacion.pdf`.

## Auditoría de contenido

El PDF es la entrega final; el PPTX original se conserva en el historial de Git.
Para reauditar, restaura ese archivo y pasa su ruta:

```sh
python3 -m pip install python-pptx
python3 scripts/verify-content.py /ruta/al/presentacion.pptx
```

El script compara todos los párrafos, celdas, captions y notas del PPTX con
`src/content.json` y falla si falta o sobra texto.

## Navegación

- `←` `→`, espacio o rueda: cambiar de diapositiva.
- `Inicio` / `Fin`: primera / última diapositiva.
- `O`: índice de diapositivas.
- `N`: notas del presentador.
- `F`: pantalla completa.
- `Esc`: cerrar índice o notas.

El stage mide 1920×1080 y se escala uniformemente al viewport, sin reflow.
