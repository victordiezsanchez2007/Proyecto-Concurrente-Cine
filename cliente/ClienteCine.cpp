#include "ClienteCine.h" 

#include <iostream> 
#include <thread> 

#include "Ordenes.h" 
#include "Protocolo.h"


// ---- POR HACER -------------------------------------------------------------         // Marca el bloque de métodos por implementar o revisar.
ClienteCine::ClienteCine(const std::string& servidor, unsigned short puerto)    // Define el constructor de ClienteCine.
    : _servidor(servidor), _puerto(puerto), _socket(_contexto) {        // Inicializa host, puerto y el socket ligado a _contexto.
}

bool ClienteCine::enviar(const std::string& texto) {        // manda una linea al servidor
    // TODO: framing (anadir protocolo::FIN_LINEA). Solo envia el hilo principal. // Nota de diseño sobre framing y concurrencia.

    std::string mensaje = texto + protocolo::FIN_LINEA;  // le pegamos el '\n' al final
    asio::error_code error;        // aqui se apunta si algo falla
    asio::write(_socket, asio::buffer(mensaje), error);         //lo mandamos entero (sin mutex: solo envia un hilo)
    return !error;       // true si ha ido bien
}

bool ClienteCine::leerLinea(std::string& linea) {                   // Define el método para leer una línea completa del servidor.
    // TODO: framing, como en el servidor, con _buffer (Tema 12) // Nota de referencia al tema y al buffer.
                 // lee una linea del servidor 
    asio::error_code error;                 // aqui se apunta si algo falla
    std::size_t n = asio::read_until(_socket,       // lee del socket...
        asio::dynamic_buffer(_buffer, protocolo::MAX_LINEA),        // .......en _buffer, maximo 200
        protocolo::FIN_LINEA, error);       //// ...hasta encontrar '\n'
    if (error || n == 0) return false;      //   el servidor ha cerrado o error de red

    linea = _buffer.substr(0, n - 1);        // copiamos la linea sin el '\n'
    if (!linea.empty() && linea.back() == '\r') {        // Comprueba si la línea termina en '\r'.
        linea.pop_back(); // Elimina el '\r' final.
    }
    _buffer.erase(0, n);            // la quitamos del buffer; lo que sobra se queda
    return true;            // Devuelve true indicando que se leyó una línea.
}



void ClienteCine::recibir() {           //define el metodo del hilo receptor.
    while (true) {                  //inicia el bucle infinito de recepcion.
    std::string linea;               //declara la variable para la línea entrante.
    if (!leerLinea(linea)) {    //comprueba si leerLinea() falló o cerró conexion.
        _consola.escribir("Se ha perdido la conexion con el servidor");    //escribe el aviso de desconexion en consola.
        break;       //sale del bucle while.
    }
    std::vector<std::string> partes = protocolo::partir(linea);          //separa la lnea en tokens.
    if (partes.empty()) continue;                //salta a la siguiente iteracion si la linea está vacia
        tratarMensaje(partes);          //procesa el mensaje recibido.
    if (partes[0] == protocolo::BYE) break;             //sale del bucle si el servidor envio BYE.
    }
}

// ---- YA HECHO (salvo los dos TODO de ejecutar) ----------------------------- // Marca el bloque de métodos ya proporcionados.

void ClienteCine::ejecutar() {       // Define el flujo principal de ejecución del cliente.
    // 1. Conectar. // resolver y conectar.
    asio::error_code error;         // Declara el objeto para errores de resolución/conexión.
    asio::ip::tcp::resolver resolver(_contexto);        // Crea el resolvedor TCP asociado a _contexto.
    asio::ip::tcp::resolver::results_type destinos = resolver.resolve(_servidor, std::to_string(_puerto), error);       // Resuelve servidor y puerto a endpoints.
    if (!error) asio::connect(_socket, destinos, error);        // Conecta el socket si no hubo error al resolver.
    if (error) {        // Comprueba si hubo error al resolver o conectar.
        _consola.escribir("Error no se puede conectar con el servidor: " + _servidor + ":" + std::to_string(_puerto));       // Muestra el error de conexión.
        return;      // Sale de ejecutar() sin continuar.
    } 



    // 2. Pedir el nombre hasta que el servidor lo acepte. // Paso 2: handshake inicial.
    
    //    Todavia no hay hilo receptor: el hilo principal lee la respuesta. // Aclara que aún no existe el hilo receptor.

    while (true) {      // Repite hasta que el servidor acepte el nombre.
        _consola.escribir("Tu nombre (una palabra):");      // Pide el nombre al usuario.
        std::string nombre;         // Declara la variable para el nombre.
        if (!std::getline(std::cin, nombre)) return;        // Sale de ejecutar() si hay EOF o error en stdin.
        std::vector<std::string> palabras = protocolo::partir(nombre);      // Divide lo escrito en palabras.
        if (palabras.size() != 1) continue;         // Vuelve a pedir el nombre si no es exactamente una palabra.
        std::string respuesta;          // Declara la variable para la respuesta del servidor.
        if (!enviar(protocolo::unir({ protocolo::HELLO, palabras[0] })) || !leerLinea(respuesta)) {         // Envía HELLO y lee respuesta.
            _consola.escribir("Se ha perdido la conexion");         // Avisa si falló el envío o la lectura.
            return;         // Sale de ejecutar() por pérdida de conexión.
        } 
        std::vector<std::string> partes = protocolo::partir(respuesta);          // Divide la respuesta en tokens.
        if (!partes.empty() && partes[0] == protocolo::WELCOME) break;      // Sale del bucle si el servidor respondió WELCOME.
        _consola.escribir(explicarError(partes));       // Muestra el error si el nombre fue rechazado.
    } 




    // 3. Lanzar el hilo receptor y pedir la lista de sesiones. // Paso 3: arranque concurrente.
    // TODO: lanzar aqui el hilo receptor, que ejecuta recibir(). // Comentario TODO original.
    
    std::thread hiloReceptor(&ClienteCine::recibir, this);   // *****Crea y lanza el hilo receptor ejecutando recibir().
    enviar(protocolo::SESSIONS);    // Solicita la lista de sesiones al servidor.
    mostrarAyuda();         // Muestra la ayuda de órdenes en consola.

    // 4. Atender las ordenes hasta "salir". // Paso 4: bucle de órdenes del usuario.   

    std::string linea;          // Declara la variable para cada orden escrita.
    bool seguir = true;         // Controla si continúa el bucle de órdenes.
    while (seguir && std::getline(std::cin, linea)) {           // Lee líneas de stdin mientras deba seguir.
        std::vector<std::string> partes = protocolo::partir(linea);         // Divide la orden en palabras.
        if (!partes.empty()) seguir = tratarOrden(partes);      // Procesa la orden si no está vacía.
    } 
    if (seguir) enviar(protocolo::QUIT);        // Envía QUIT si salió por EOF sin haber puesto "salir".

    // TODO: esperar a que termine el hilo receptor (termina al recibir BYE 
    //       o al cerrarse la conexion). // sobre cuándo termina el hilo.


    if (hiloReceptor.joinable()) {       // Comprueba si el hilo receptor se puede unir.
        hiloReceptor.join();        // Espera a que termine hiloReceptor.
    } 
} 

bool ClienteCine::tratarOrden(const std::vector<std::string>& partes) {         // Traduce y envía una orden del usuario.
    // Las ordenes en minusculas; sesiones y butacas en mayusculas (f5 -> F5). 

    std::string orden = protocolo::minusculas(partes[0]);       // Pasa la orden a minúsculas.
    std::vector<std::string> argumentos;            // Declara el vector de argumentos normalizados.
    for (const std::string& p : protocolo::resto(partes, 1)) {      // Recorre los argumentos a partir del índice 1.
        argumentos.push_back(protocolo::mayusculas(p));      // Añade cada argumento en mayúsculas.
    } 

    bool enviado = true;             // Inicializa el estado de envío como correcto.
    if (orden == ordenes::SESIONES && argumentos.empty()) {             // Comprueba si la orden es "sesiones" sin argumentos.
        enviado = enviar(protocolo::SESSIONS);          // Envía SESSIONS al servidor.
    }
    else if (orden == ordenes::VER && argumentos.size() == 1) {         // Comprueba si la orden es "ver <sesion>".
        enviado = enviar(protocolo::unir({ protocolo::MAP, argumentos[0] }));       // Envía MAP <sesion>.
    }
    else if (orden == ordenes::RESERVAR || orden == ordenes::CANCELAR) {        // Comprueba si es reservar o cancelar.
        std::string sesion = _estado.sesionActual();            // Obtiene la sesión actualmente seleccionada.
        if (sesion.empty()) {            // Comprueba si no hay sesión activa.
            _consola.escribir("Primero elige una sesion con " + ordenes::VER); // Pide elegir una sesión primero.
        }
        else if (argumentos.empty()) { // Comprueba si no se indicaron butacas.
            _consola.escribir("Indica al menos una butaca, por ejemplo: " + orden + " F5");      // Muestra un ejemplo de uso.
        }
        else { // Caso válido: hay sesión y butacas.
            std::string tipo = (orden == ordenes::RESERVAR) ? protocolo::RESERVE : protocolo::CANCEL;       // Selecciona RESERVE o CANCEL.
            enviado = enviar(protocolo::unir({ tipo, sesion, protocolo::unir(argumentos) }));   // Envía la orden de butacas al servidor.
        } 
    }
    else if (orden == ordenes::SALIR) {         // Comprueba si la orden es "salir".
        enviar(protocolo::QUIT);        // Envía QUIT al servidor.
        return false;           // Devuelve false para terminar el bucle de órdenes.
    }
    else {          // Cualquier otra orden o formato no válido.
        mostrarAyuda();         // Muestra la ayuda de órdenes.
    }

    if (!enviado) {         // Comprueba si falló el envío.
        _consola.escribir("Se ha perdido la conexion con el servidor");         // Informa de la pérdida de conexión.
        return false;       // Devuelve false para cortar el bucle.
    } 
    return true;        // Devuelve true para seguir leyendo órdenes.
} 

void ClienteCine::dibujar() {        // Dibuja en consola el mapa de la sesión activa.
    std::string mapa = _estado.mapa();      // Obtiene el mapa guardado en _estado.
    if (mapa.empty()) return;   // Sale si todavía no hay mapa.
    _consola.dibujarMapa(_estado.cabecera(_estado.sesionActual()), mapa,        // Pasa cabecera y mapa a dibujarMapa...
        protocolo::FILAS, protocolo::COLUMNAS);         // junto con filas y columnas.
} 

void ClienteCine::tratarMensaje(const std::vector<std::string>& partes) { // Procesa un mensaje recibido del servidor.
    const std::string& tipo = partes[0]; // Obtiene el tipo de mensaje.

    if (tipo == protocolo::SESSION && partes.size() >= 4) {         // Comprueba si es un mensaje SESSION válido.

        // SESSION S1 18:00 Pelicula 1   (el titulo puede tener espacios)       
        std::string titulo = protocolo::unir(protocolo::resto(partes, 3));      // Une las palabras del título.
        _estado.guardarSesion(partes[1], partes[2] + " - " + titulo);        // Guarda la sesión en _estado.
        _consola.escribir("  " + partes[1] + "  " + partes[2] + "  " + titulo);     // Imprime la sesión en consola.
    }
    else if (tipo == protocolo::END) {          // Comprueba si es END.
        // fin de la lista de sesiones: nada que hacer // Fin de listado sin acción adicional.
    }
    else if (tipo == protocolo::MAP && partes.size() == 3) {        // Comprueba si es un mensaje MAP válido.
        _estado.ponerMapa(partes[1], partes[2]);         // Guarda el mapa de la sesión en _estado.
        dibujar();       // Redibuja el mapa en consola.
    }
    else if (tipo == protocolo::OK && partes.size() >= 4) {         // Comprueba si es OK de reserva o cancelación.
        // OK RESERVE S1 F5 F6   /   OK CANCEL S1 F5 // Ejemplos de formato OK.

        std::vector<std::string> butacas = protocolo::resto(partes, 3);     // Extrae las butacas confirmadas.
        bool reserva = (partes[1] == protocolo::RESERVE);       // Indica si fue reserva (true) o cancelación (false).
        _consola.escribir((reserva ? "Reservadas: " : "Canceladas: ") + protocolo::unir(butacas));      // Muestra las butacas confirmadas.
        if (_estado.cambiarButacas(partes[2], butacas, reserva ? protocolo::MIA : protocolo::LIBRE)) {      // Actualiza el estado local.
            dibujar(); // Redibuja el mapa si cambió.
        } 
    }
    else if ((tipo == protocolo::TAKEN || tipo == protocolo::FREED) && partes.size() >= 3) { // Comprueba si es TAKEN o FREED.
        // TAKEN S1 F5 F6   /   FREED S1 F5 // Ejemplos de formato de notificación.
        std::vector<std::string> butacas = protocolo::resto(partes, 2); // Extrae las butacas afectadas.
        std::string simbolo = (tipo == protocolo::TAKEN) ? protocolo::OCUPADA : protocolo::LIBRE; // Elige símbolo OCUPADA o LIBRE.
        if (_estado.cambiarButacas(partes[1], butacas, simbolo)) dibujar(); // Actualiza y redibuja si cambia.
    }
    else if (tipo == protocolo::ERR) {      //Comprueba si es un mensaje ERR.
        _consola.escribir(explicarError(partes));       // Muestra la explicación del error.
    }
    else if (tipo == protocolo::BYE) {          //Comprueba si es BYE.
        _consola.escribir("Hasta pronto");      // Muestra el mensaje de despedida.
    }
    else {      // Cualquier otro mensaje no reconocido.
        _consola.escribir("Mensaje desconocido: " + protocolo::unir(partes));       // Informa del mensaje desconocido.
    } // Cierra el if/else de tratarMensaje.
} 

void ClienteCine::mostrarAyuda() {          //Muestra la línea de ayuda con las órdenes.
    _consola.escribir("Ordenes: " + ordenes::SESIONES + " | " + ordenes::VER + " S1 | " +           //Escribe el inicio de la ayuda
        ordenes::RESERVAR + " F5 F6 | " + ordenes::CANCELAR + " F5 | " +            //las órdenes intermedias
        ordenes::SALIR);            //y la orden de salir
} 

std::string ClienteCine::explicarError(const std::vector<std::string>& partes) {            //Convierte un ERR en texto legible.
    std::string codigo = partes.size() >= 2 ? partes[1] : "";       //Obtiene el código de error si existe.
    std::string detalle = partes.size() >= 3 ? partes[2] : "";          //Obtiene el detalle si existe.
    if (codigo == protocolo::TAKEN) {           //Comprueba error TAKEN.
        return "La butaca " + detalle + " ya esta ocupada. No se ha reservado ninguna.";        //Devuelve mensaje de butaca ocupada.
    } 
    if (codigo == protocolo::NOT_YOURS) {           // Comprueba error NOT_YOURS.
        return "La butaca " + detalle + " no es tuya. No se ha cancelado ninguna.";         // Devuelve mensaje de butaca no propia.
    } 
    if (codigo == protocolo::BAD_SEAT) {        // Comprueba error BAD_SEAT.
        std::string reglas = "de A1 a H10, como mucho " + std::to_string(protocolo::MAX_BUTACAS);           // Construye el texto de reglas.
        if (detalle.empty()) return "Butacas incorrectas (" + reglas + ").";        // Devuelve mensaje genérico si no hay detalle.
        return "Butaca incorrecta " + detalle + " (" + reglas + ").";           // Devuelve mensaje con la butaca inválida.
    } 
    if (codigo == protocolo::NO_SESSION) return "No existe la sesion " + detalle;       //Devuelve error de sesión inexistente.
    if (codigo == protocolo::NAME_TAKEN) return "Ese nombre ya esta en uso. Elige otro.";       //Devuelve error de nombre repetido.
    if (codigo == protocolo::NO_NAME) return "Todavia no te has presentado con un nombre.";         //Devuelve error de falta de HELLO.
    if (codigo == protocolo::BAD_COMMAND) return "El servidor no ha entendido el mensaje.";         //Devuelve error de comando inválido.
    return "Error del servidor: " + protocolo::unir(partes);            //Devuelve mensaje genérico para otros errores.
} 