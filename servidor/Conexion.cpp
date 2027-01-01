#include "Conexion.h"

#include "Protocolo.h"

Conexion::Conexion(asio::ip::tcp::socket socket) : _socket(std::move(socket)) {
}

bool Conexion::leerLinea(std::string& linea, bool& demasiadoLarga) {   // lee una linea del cliente
    // TODO: framing. Requisito de concurrencia 8 ("Lectura de lineas como en el Tema 12"),
    //       con protocolo::FIN_LINEA y protocolo::MAX_LINEA.
    demasiadoLarga = false;                                            // por defecto no es demasiado larga
    asio::error_code error;                                            // aqui se apunta si algo falla

    std::size_t n = asio::read_until(_socket,                          // lee del socket...
                                     asio::dynamic_buffer(_buffer, protocolo::MAX_LINEA),  // ...en _buffer, maximo 200
                                     protocolo::FIN_LINEA, error);     // ...hasta encontrar '\n'

    if (error == asio::error::not_found) {                             // 200 bytes sin '\n'
        demasiadoLarga = true;                                         // avisamos de linea demasiado larga
        return false;                                                  // no hay linea valida
    }
    if (error) return false;                                           // el cliente se ha ido o error de red

    linea = _buffer.substr(0, n - 1);                                  // copiamos la linea sin el '\n'
    _buffer.erase(0, n);                                               // la quitamos del buffer; lo que sobra se queda
    return true;                                                       // hay linea
}


bool Conexion::enviar(const std::string& texto) {   // manda una linea al cliente
    // TODO: framing (anadir protocolo::FIN_LINEA) y requisito de concurrencia 5
    //       ("Escritura en un socket protegida").
    std::lock_guard<std::mutex> lk(_mutexEnvio);                       // coge el mutex: solo un hilo escribe a la vez
    std::string mensaje = texto + protocolo::FIN_LINEA;                // le pegamos el '\n' al final
    asio::error_code error;                                            // aqui se apunta si algo falla
    asio::write(_socket, asio::buffer(mensaje), error);                // lo mandamos entero
    return !error;                                                     // true si ha ido bien (el mutex se suelta aqui)
}


std::string Conexion::descripcion() {   // devuelve "ip:puerto" del cliente
    // TODO: "ip:puerto" del otro extremo, sin excepciones (con asio::error_code).
    asio::error_code error;                                            // aqui se apunta si algo falla
    asio::ip::tcp::endpoint cliente = _socket.remote_endpoint(error);  // direccion del otro extremo
    if (error) return "desconocido";                                   // si no se puede saber
    return cliente.address().to_string() + ":"                         // la IP...
           + std::to_string(cliente.port());                           // ...y el puerto
}

