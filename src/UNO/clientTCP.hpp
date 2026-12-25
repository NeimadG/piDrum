#pragma once

#ifdef BUILD_SIMU

#include <string>
#include <vector>
#include <stdexcept>
#include <cstring>
#include <cstdint>
#include <thread>
#include <chrono>

// En-têtes réseau POSIX
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>

class TcpClient {
private:
    int sockfd_ = -1;

public:
    /**
     * Constructeur : tente de se connecter en boucle jusqu'à réussite.
     * @param host Adresse IP ou nom d'hôte du serveur (ex: "127.0.0.1")
     * @param port Port du serveur (ex: 8080)
     * @param retryDelayMs Délai d'attente entre deux tentatives en millisecondes
     */
    TcpClient(const std::string& host, uint16_t port, int retryDelayMs = 1000) {
        struct addrinfo hints{}, *res = nullptr;
        hints.ai_family = AF_INET;       // IPv4 (utiliser AF_UNSPEC pour IPv4/IPv6)
        hints.ai_socktype = SOCK_STREAM; // TCP

        std::string portStr = std::to_string(port);
        if (getaddrinfo(host.c_str(), portStr.c_str(), &hints, &res) != 0) {
            throw std::runtime_error("Impossible de résoudre l'adresse : " + host);
        }

        // Boucle infinie jusqu'à ce que la connexion soit acceptée
        while (true) {
            sockfd_ = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
            if (sockfd_ < 0) {
                freeaddrinfo(res);
                throw std::runtime_error("Erreur lors de la création du socket");
            }

            printf("Tentative de connexion à %s:%d ... \n", host.c_str(), port);
            if (connect(sockfd_, res->ai_addr, res->ai_addrlen) == 0) {
                // Connexion réussie !
                printf("Connecté à %s:%d\n", host.c_str(), port);
                break;
            }

            // Échec : on ferme le socket invalide et on attend avant de réessayer
            close(sockfd_);
            sockfd_ = -1;
            std::this_thread::sleep_for(std::chrono::milliseconds(retryDelayMs));
        }

        freeaddrinfo(res);
    }

    // Destructeur : ferme proprement la connexion (RAII)
    ~TcpClient() {
        if (sockfd_ >= 0) {
            close(sockfd_);
        }
    }

    // Empêcher la copie pour éviter la double fermeture du descripteur
    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;

    /**
     * Retourne le file descriptor de la connexion TCP établie.
     */
    int getSerialFd() const noexcept {
        return sockfd_;
    }

    /**
     * Écrit des données brutes sur la connexion TCP.
     * S'assure que la totalité des octets demandés est envoyée.
     */
    ssize_t write(const void* data, size_t size) {
        const uint8_t* ptr = static_cast<const uint8_t*>(data);
        size_t totalSent = 0;

        while (totalSent < size) {
            ssize_t sent = ::send(sockfd_, ptr + totalSent, size - totalSent, 0);
            if (sent <= 0) {
                return sent; // Erreur (-1) ou connexion fermée (0)
            }
            totalSent += static_cast<size_t>(sent);
        }
        return static_cast<ssize_t>(totalSent);
    }

    // Surcharge pratique pour envoyer directement une std::string
    ssize_t write(const std::string& message) {
        return write(message.data(), message.size());
    }

    /**
     * Lit les données disponibles sur la connexion TCP.
     * @return Nombre d'octets lus, 0 si déconnecté, -1 en cas d'erreur.
     */
    ssize_t read(void* buffer, size_t maxSize) {
        return ::recv(sockfd_, buffer, maxSize, 0);
    }
};

#endif
