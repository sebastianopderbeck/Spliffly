# Instalar Spliffly en FL Studio

Para Windows 11 de 64 bits.

1. Iniciá sesión en GitHub, abrí la [última compilación correcta](https://github.com/sebastianopderbeck/Spliffly/actions?query=is%3Asuccess) y descargá **Spliffly-Windows** desde la sección **Artifacts**. El botón **Code > Download ZIP** baja el código fuente, no el plugin.
2. Cerrá FL Studio y descomprimí `Spliffly-Windows.zip`.
3. Copiá la carpeta `Spliffly.vst3` completa, sin abrirla, en `C:\Program Files\Common Files\VST3`. Windows va a pedir permiso de administrador.
4. Abrí FL Studio y entrá en **Options > Manage plugins**.
5. Tocá **Find installed plugins**. Spliffly tiene que aparecer entre los efectos.
6. En el mixer, elegí un slot de efecto y seleccioná **Spliffly**.

El plugin no está firmado, así que Windows puede mostrar una advertencia.

## Actualizar

Cerrá FL Studio y reemplazá `Spliffly.vst3` por la versión nueva. Tus proyectos conservan la configuración.

## Quitar

Cerrá FL Studio y borrá `C:\Program Files\Common Files\VST3\Spliffly.vst3`.
