#!/bin/bash

DIRECTORIOS=("./kernel" "./memoria" "./cpu" "./io")

read -p "Ingrese el nombre del campo a modificar (ej: IP_MEMORIA): " CAMPO
read -p "Ingrese el nuevo valor para $CAMPO: " VALOR

if [ -z "$CAMPO" ] || [ -z "$VALOR" ]; then
  echo "Campo o valor vacío. Abortando."
  exit 1
fi

for directorio in "${DIRECTORIOS[@]}"; do
  for archivo in "$directorio"/config/*.config; do
    if [ -f "$archivo" ]; then
      if grep -q "^$CAMPO=" "$archivo"; then
        echo "Modificando $archivo..."
        sed -i "s/^$CAMPO=.*/$CAMPO=$VALOR/" "$archivo"
      else
        echo "No se encontró $CAMPO en $archivo, no se modifica."
      fi
    fi
  done
done

echo "Actualización completada. Todos los archivos con $CAMPO fueron actualizados a $VALOR."