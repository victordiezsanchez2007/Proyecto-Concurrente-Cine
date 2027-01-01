#include "Servidor.h"

#include <exception>
#include <iostream>
#include <thread>

#include "Protocolo.h"
 // namespace

// Para leer una peticion:   std::vector<std::string> partes = protocolo::partir(linea);
//                           if (partes[0] == protocolo::RESERVE) ...
// Para montar un mensaje:   protocolo::unir({protocolo::OK, protocolo::RESERVE, sesion, ...})
// Las butacas de RESERVE S1 F5 F6:  protocolo::resto(partes, 2)  ->  {"F5", "F6"}


Servidor::Servidor(unsigned short puerto, Cine& cine)    // Inicializa el servidor con el puerto y la referencia al cine.
    : _aceptador(_contexto), _cine(cine) {     // Inicializa el aceptador con el contexto y guarda la referencia al cine.
	asio::error_code ec;    // Declara un objeto para capturar errores de ASIO.
	asio::ip::tcp::endpoint endpoint(asio::ip::tcp::v4(), puerto);              // Crea un endpoint TCP para IPv4 en el puerto especificado.
	_aceptador.open(endpoint.protocol(), ec);               // Abre el aceptador con el protocolo del endpoint y captura cualquier error en ec.
	if(!ec){ //Comprueba si no hubo error al abrir el aceptador.
		_aceptador.set_option(asio::socket_base::reuse_address(true), ec);  // Configura la opción de reutilización de dirección para el aceptador y captura cualquier error en ec.
    }
	if(!ec){  // Comprueba si no hubo error al configurar la opción de reutilización de dirección.
		_aceptador.bind(endpoint, ec);  // Vincula el aceptador al endpoint y captura cualquier error en ec.
    }
	if(!ec){      // Comprueba si no hubo error al vincular el aceptador.
		_aceptador.listen(asio::socket_base::max_listen_connections, ec);   // Pone el aceptador en modo de escucha con el máximo de conexiones pendientes y captura cualquier error en ec.
    }
	if(ec){   // Comprueba si hubo algún error en cualquiera de los pasos anteriores.
		mostrar("Error iniciando servidor: " + ec.message());     // Muestra el mensaje de error en la consola.
    }
}


void Servidor::ejecutar() {    // Inicia el bucle principal del servidor para aceptar conexiones entrantes.
    mostrar("Servidor escuchando");  
	while (true) {  // Bucle infinito para aceptar conexiones entrantes.
		asio::ip::tcp::socket socket(_contexto);   // Crea un socket TCP para aceptar la conexión entrante.
		asio::error_code ec;    // Declara un objeto para capturar errores de ASIO durante la aceptación de la conexión.
		_aceptador.accept(socket, ec);   // Acepta una conexión entrante y captura cualquier error en ec.
		if (ec) {   // Comprueba si hubo un error al aceptar la conexión.
			mostrar("Error en accept: " + ec.message());   
			continue;    // Continúa con la siguiente iteración del bucle para aceptar otra conexión.
        }
		std::thread(&Servidor::atender, this, std::move(socket)).detach();   // Crea un hilo separado para atender la conexión aceptada y lo separa del hilo principal.
    }
}


void Servidor::mostrar(const std::string& texto) {   // Muestra un mensaje en la consola de manera segura para hilos.
	std::lock_guard<std::mutex> lock(_mutexConsola);  // Bloquea el mutex para asegurar que solo un hilo pueda escribir en la consola a la vez.
	std::cout << texto << '\n'; 
}


void Servidor::atender(asio::ip::tcp::socket socket) {     // Maneja la comunicación con un cliente en un hilo separado.
	Conexion conexion(std::move(socket));      // Crea un objeto Conexion para manejar la comunicación con el cliente, moviendo el socket al objeto.
	std::string nombre;  // Declara una variable para almacenar el nombre del cliente.

	while (nombre.empty()) {   // Bucle para obtener un nombre válido del cliente.
		std::string linea;   // Declara una variable para almacenar la línea recibida del cliente.
		bool demasiadoLarga = false;      // Declara una variable para indicar si la línea recibida es demasiado larga.
		if (!conexion.leerLinea(linea, demasiadoLarga)) {           // Intenta leer una línea del cliente y verifica si hubo un error o si la conexión se cerró.
            if (demasiadoLarga) { 
				conexion.enviar(protocolo::unir({ protocolo::ERR, protocolo::BAD_COMMAND }));   // Envía un mensaje de error al cliente indicando que el comando es inválido debido a la longitud excesiva.
                continue; 
            }
			mostrar("Cliente desconectado antes de HELLO: " + conexion.descripcion());  // Muestra un mensaje indicando que el cliente se desconectó antes de enviar un mensaje HELLO.
            return;
        }
   

		std::vector<std::string> partes = protocolo::partir(linea);   // Divide la línea recibida en partes utilizando el protocolo definido.
		if (partes.empty()) {  // Si la línea está vacía, continúa esperando una línea válida.
            continue;
        }
		if (partes[0] == protocolo::QUIT) {  // Comprueba si el cliente envió un mensaje QUIT.
			conexion.enviar(protocolo::BYE);  // Envía un mensaje BYE al cliente para indicar que la conexión se cerrará.
            return;
        }
		if (partes[0] != protocolo::HELLO || partes.size() < 2 || partes[1].empty()) {   // Comprueba si el mensaje recibido no es un HELLO válido.
			conexion.enviar(protocolo::unir({ protocolo::ERR, protocolo::NO_NAME }));  // Envía un mensaje de error al cliente indicando que no se proporcionó un nombre válido.
            continue; 
        }

		const std::string candidato = partes[1];   // Obtiene el nombre candidato del cliente desde el mensaje HELLO.
		if (!_clientes.anadir(candidato, conexion)) {   // Intenta añadir el nombre del cliente a la lista de clientes conectados.
			conexion.enviar(protocolo::unir({ protocolo::ERR, protocolo::NAME_TAKEN, candidato }));  // Envía un mensaje de error al cliente indicando que el nombre ya está en uso.
            continue;
        }

		nombre = candidato;   // Asigna el nombre válido al cliente y sale del bucle para continuar con la comunicación.
		mostrar("Cliente conectado: " + nombre + " (" + conexion.descripcion() + ")");  
		conexion.enviar(protocolo::unir({ protocolo::WELCOME, nombre })); // Envía un mensaje WELCOME al cliente confirmando que se ha conectado exitosamente con el nombre proporcionado.
    }

	while (true) {  
		std::string linea;  // Declara una variable para almacenar la línea recibida del cliente.
		bool demasiadoLarga = false;  
		if (!conexion.leerLinea(linea, demasiadoLarga)) {  // Intenta leer una línea del cliente y verifica si hubo un error o si la conexión se cerró.
			if (demasiadoLarga) {   
				conexion.enviar(protocolo::unir({ protocolo::ERR, protocolo::BAD_COMMAND }));  // Envía un mensaje de error al cliente indicando que el comando es inválido debido a la longitud excesiva.
				continue;  // Continúa esperando una línea válida del cliente.
			}
            mostrar("Cerrando conexion: " + nombre);  
			break;  // Sale del bucle si la conexión se cerró o hubo un error al leer la línea.
        }
        

		std::vector<std::string> partes = protocolo::partir(linea);  // Divide la línea recibida en partes utilizando el protocolo definido.
        if (partes.empty()) {  
			continue;  // Continúa esperando una línea válida si la línea recibida está vacía.
        }
		if (partes[0] == protocolo::QUIT) {  // Comprueba si el cliente envió un mensaje QUIT.
			conexion.enviar(protocolo::BYE); // Envía un mensaje BYE al cliente para indicar que la conexión se cerrará.
            break; 
        }
		if (!tratarPeticion(conexion, nombre, partes)) {   // Intenta tratar la petición del cliente y verifica si fue exitosa.
			break; // Sale del bucle si la petición no pudo ser tratada correctamente.
        }
    }

    _clientes.quitar(nombre);  
    mostrar("Cliente desconectado: " + nombre); 
}


bool Servidor::tratarPeticion(Conexion& conexion, const std::string& nombre,  // Procesa una petición del cliente y devuelve true si se pudo tratar correctamente.
	const std::vector<std::string>& partes) {		
    // TODO: SESSIONS, MAP, RESERVE y CANCEL (tabla "Peticiones del cliente").
    //       Los avisos TAKEN y FREED, segun el apartado "Avisos del servidor".
	return false;  // Devuelve false si la petición no pudo ser tratada correctamente.
}



// ---- YA HECHO -------------------------------------------------------------

std::string Servidor::textoError(const Resultado& r, const std::string& sesion) {		// Convierte un Resultado en un mensaje ERR para enviar al cliente.
	std::vector<std::string> partes = { protocolo::ERR };  // Inicializa el vector de partes con el código de error ERR.
	switch (r.motivo) { // Evalúa el motivo del resultado para determinar el código de error específico.
	case Motivo::SinSesion: partes.push_back(protocolo::NO_SESSION); partes.push_back(sesion); break;  // Si no hay sesión, agrega NO_SESSION y el nombre de la sesión al mensaje de error.
	case Motivo::Ocupada:   partes.push_back(protocolo::TAKEN); break;  // Si la butaca está ocupada, agrega TAKEN al mensaje de error.
	case Motivo::NoEsTuya:  partes.push_back(protocolo::NOT_YOURS); break;		// Si la butaca no es del cliente, agrega NOT_YOURS al mensaje de error.
	default:                partes.push_back(protocolo::BAD_SEAT); break;  // Para cualquier otro motivo, agrega BAD_SEAT al mensaje de error.
    }
	if (r.motivo != Motivo::SinSesion && !r.butaca.empty()) partes.push_back(r.butaca);  // Si el motivo no es SinSesion y hay una butaca específica, agrega la butaca al mensaje de error.
	return protocolo::unir(partes);   // Devuelve el mensaje de error completo como una cadena unida por espacios.
}
