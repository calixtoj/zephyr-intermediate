# Laboratorio 7: aislamiento del parser

El parser procesa comandos sin comprobar el índice de la tabla de ajustes.
Para limitar el alcance de ese error, se habilita `CONFIG_USERSPACE` y se crea
el thread del parser con `K_USER`. Los archivos `src/parser.c` y
`src/credentials.c` se conservan sin cambios.

## Ejecución

Con la imagen Docker `zephyr-sb:3.7.2` preparada según `SETUP.md`, ejecutar:

```sh
cd lab7
./run.sh
```

El script compila con Zephyr 3.7.2 para `mps2/an521/cpu0` y ejecuta la
aplicación en QEMU. El timeout de QEMU es normal.

## Resultado observado

Antes del cambio, `get=0` devolvió `led=off` y los comandos de prueba
mostraron la clave de ejemplo. Después del cambio, `get=0` continuó funcionando
y el primer comando de ataque produjo una MPU fault sin imprimir la clave.
La dirección MMFAR observada, `0x38003240`, coincidió con el símbolo
`device_key` del ELF de esa compilación. Las direcciones pueden variar entre
compilaciones. La configuración probada detuvo el sistema tras la falla.
