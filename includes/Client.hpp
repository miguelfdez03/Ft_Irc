#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <string>
# include <iostream>

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                             CLASE CLIENT                                    **
** ═══════════════════════════════════════════════════════════════════════════ **
** Representa a un cliente conectado al servidor IRC.                         **
** Administra:                                                                 **
**  1. Identidad de red: descriptor de socket (fd) e IP/hostname.              **
**  2. Identidad IRC: nickname, username y realname.                          **
**  3. Estado de autenticación: verificación de PASS y registro completo.      **
**  4. Buffers de red: acumulación de paquetes TCP entrantes (inBuffer) y cola **
**     de salida no bloqueante (outBuffer) para el bucle de poll().            **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

class Client
{
	private:
		// ─── Identidad de Red ────────────────────────────────────────────── //
		int			_fd;			// File descriptor asignado tras accept()
		std::string	_hostname;		// IP o host del cliente (obtenido con inet_ntoa)

		// ─── Identidad IRC (Protocolo RFC 2812) ──────────────────────────── //
		std::string	_nickname;		// Asignado mediante comando NICK
		std::string	_username;		// Asignado mediante comando USER (primer parámetro)
		std::string	_realname;		// Asignado mediante comando USER (último parámetro trailing)

		// ─── Flags de Autenticación y Registro ───────────────────────────── //
		// Un cliente solo puede operar en canales o mensajería cuando _isRegistered es true.
		// Para registrarse debe cumplir: PASS correcto + NICK asignado + USER asignado.
		bool		_hasPassword;	// true si envió PASS con la clave correcta del servidor
		bool		_isRegistered;	// true cuando completó PASS, NICK y USER (trigger de 001..004)

		// ─── Buffers de Entrada / Salida (Manejo de TCP y poll) ──────────── //
		// inBuffer: TCP es orientado a stream (flujo continuo de bytes). Un comando
		// puede llegar en varios recv() (test de nc con Ctrl+D) o varios comandos
		// en un solo recv(). Se acumula aquí hasta extraer líneas delimitadas por \r\n.
		std::string	_inBuffer;

		// outBuffer: Cuando queremos enviar datos a un cliente congelado (ej: test Ctrl+Z),
		// send() no puede bloquear el servidor. Encolamos aquí los mensajes y el bucle
		// de poll() vaciará este buffer cuando el socket marque POLLOUT.
		std::string	_outBuffer;

		// Constructor privado por defecto para obligar a pasar siempre el FD y hostname
		Client(void);

	public:
		// Constructor principal: invocado en Server::_acceptClient()
		Client(int fd, const std::string &hostname);
		Client(const Client &other);
		Client &operator=(const Client &other);
		~Client(void);

		// ─── Getters de Red ──────────────────────────────────────────────── //
		int					getFd(void) const;
		const std::string	&getHostname(void) const;

		// ─── Getters y Setters de Identidad IRC ──────────────────────────── //
		const std::string	&getNickname(void) const;
		void				setNickname(const std::string &nick);

		const std::string	&getUsername(void) const;
		void				setUsername(const std::string &user);

		const std::string	&getRealname(void) const;
		void				setRealname(const std::string &real);

		// Devuelve el prefijo estándar IRC para mensajes: "nick!user@hostname"
		std::string			getPrefix(void) const;

		// ─── Control de Autenticación ────────────────────────────────────── //
		bool				hasPassword(void) const;
		void				setPasswordVerified(bool verified);

		bool				isRegistered(void) const;
		void				setRegistered(bool registered);

		// ─── Gestión de Buffer de Entrada (inBuffer) ─────────────────────── //
		std::string			&getInBuffer(void);
		const std::string	&getInBuffer(void) const;
		void				appendToInBuffer(const std::string &data);
		void				eraseInBuffer(size_t length);
		void				clearInBuffer(void);

		// ─── Gestión de Buffer de Salida (outBuffer) ─────────────────────── //
		std::string			&getOutBuffer(void);
		const std::string	&getOutBuffer(void) const;
		void				appendToOutBuffer(const std::string &data);
		void				trimOutBuffer(size_t sentBytes);
		void				clearOutBuffer(void);
};

#endif

