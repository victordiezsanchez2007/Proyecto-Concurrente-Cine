# Registro de uso de IA

Este registro es obligatorio. Una entrada por cada prompt hecho a una IA (ChatGPT, Claude, Copilot Chat, Gemini...) y por cada sugerencia de autocompletado con IA del IDE que se acepte (Copilot, IntelliCode, el de CLion...), en el orden en que se hicieron. Si el equipo no ha usado ninguna IA, escribidlo aqui.

---

## Entrada 1

- **Fecha:** 16/12/2026
- **Persona:** Victor Diez Sanchez
- **Herramienta:** Claude, usado como apoyo orientativo
- **Por que se ha preguntado** (que problema o que duda habia): queria orientarme sobre como implementar el framing de Conexion y ClienteCine siguiendo el material de los Temas 9 a 12.

- **Prompt** (orientativo): ¿Podrias orientarme sobre como implementar el framing de Conexion y ClienteCine usando unicamente los conceptos y ejemplos de los Temas 9 a 12? Explicame las decisiones principales para que pueda escribir y entender mi propio codigo.

- **Que se ha usado de la respuesta y que se ha descartado, y por que:** se tomaron como referencia las explicaciones sobre `Conexion::leerLinea`, `enviar` y `descripcion`, y sobre `ClienteCine::enviar` y `leerLinea`. Despues se comprobo el codigo linea a linea con los ejemplos del Tema 12 (`ej02_lineas_servidor.cpp`, `ej04_calc_cliente.cpp`, `servidor_almacen.h`). Se descartaron los comentarios demasiado largos.

- **Como ha ayudado:** sirvio como orientacion para entender el framing; despues se repasaron las funciones linea a linea hasta poder explicarlas sin consultar la explicacion.

- **Que concepto se ha aprendido o aclarado:** TCP es un flujo de bytes y no separa mensajes, por eso se usa `\n` como delimitador. El buffer va como miembro para guardar lo que sobra entre lecturas. `Conexion::enviar` necesita mutex porque escriben dos hilos en el mismo socket; en el cliente solo envia un hilo.

---

## Entrada 2

- **Fecha:** 16/12/2026
- **Persona:** Victor Diez Sanchez
- **Herramienta:** Claude, usado como apoyo orientativo
- **Por que se ha preguntado:** queria entender cada linea del codigo antes de subirlo y poder explicarlo.

- **Prompt** (orientativo): ¿Puedes explicarme paso a paso que hace cada linea de estas funciones? Centrate en `read_until`, `dynamic_buffer`, `substr`, `erase`, `asio::write` y `error_code`, para que pueda comprender el codigo y explicarlo con mis propias palabras.

- **Que se ha usado y que se ha descartado:** se utilizo la explicacion como material de estudio; no se copio contenido al proyecto.

- **Como ha ayudado:** ayudo a comprender las funciones y a prepararse para explicarlas en la defensa.

- **Que concepto se ha aprendido o aclarado:** el uso de `read_until`, `dynamic_buffer`, `substr`, `erase`, `asio::write` y `error_code`.

## Entrada 1
- Fecha: 01/01/2027
- Persona: Brayan - Git: Brian
- Archivos: ClienteCine.cpp Servidor.cpp 
- Herramienta: Gemini, usado como apoyo orientativo y de depuración
- Por qué se ha preguntado: verificar el ciclo del hilo receptor y si estaba bien, revisar el flujo de HELLO/QUIT y resolver conflictos de rebase/stash sin pisar archivos de los otros compañeros.
- Prompt: ¿Por qué falla el enlace de servidor.exe, qué hace Conexion::leerLinea en este flujo y cómo resolver un conflicto de rebase/stash dejando fuera servidor/Conexion.cpp?
- Qué se ha usado y qué se ha descartado: se usaron los diagnósticos y pasos de Git como guía; se descartó incorporar cambios locales de servidor/Conexion.cpp y ListaClientes.cpp en mis commits para no tener conflictos con esos archivos de mis compañeros.
- Cómo me ha ayudado: permitió aislar el proceso bloqueado, separar los commits de cliente y servidor, completar el rebase sobre main y dejar el árbol limpio.
- Qué concepto se ha aprendido o aclarado: manejo de error_code/not_found en read_until, ciclo de vida de std::thread (detach/join), resolución de rebase/stash y alcance de commits en trabajo en equipo.