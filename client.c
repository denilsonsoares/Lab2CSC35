#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#define SERVER_PORT 12345      /* arbitrário, mas cliente e servidor devem combinar */
#define BUF_SIZE 1024          /* tamanho do bloco de transferência */

void fatal(char *string)
{
    printf("%s\n", string);
    exit(1);
}

bool verificar_prefixo(const char *string, const char *prefixo) {
    return strncmp(string, prefixo, strlen(prefixo)) == 0;
}

int main(int argc, char **argv)
{
    int c, s, bytes;
    char buf[BUF_SIZE];        /* buffer para arquivo de entrada */
    struct hostent *h;         /* informações sobre servidor */
    struct sockaddr_in channel;/* mantém endereço IP */
    char* hello = "Hello from client";
    char* PrefixoMyGet = "MyGet";
    size_t len_prefixo_my_get = strlen(PrefixoMyGet);
    char* PrefixoMyLastAccess = "MyLastAccess";
    if (argc != 3) fatal("Usage: client server-name file-name");
    h = gethostbyname(argv[1]); /* pesquisa endereço IP do host */
    if (!h) fatal("gethostbyname failed");

    s = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP); 
    if (s < 0) fatal("socket");

    memset(&channel, 0, sizeof(channel));       /* Inicializa todos os bytes da estrutura channel com valor zero */
    channel.sin_family = AF_INET;               /* Address Family IPv4 */
    memcpy(&channel.sin_addr.s_addr, h->h_addr, h->h_length); /* Copia endereço IP do servidor para o soquete */
    channel.sin_port = htons(SERVER_PORT);      /* Define a porta do servidor */

    c = connect(s, (struct sockaddr *) &channel, sizeof(channel)); /* Inicia conexão */
    if (c < 0) fatal("connect failed");

    recv(s, buf, BUF_SIZE, 0);
    printf("%s\n", buf);
    memset(buf,0,BUF_SIZE);
    char message[BUF_SIZE];
    int str_len;
    while (1) {
        fputs("Input message (Q to quit): ", stdout);
        fgets(message, BUF_SIZE, stdin);
        str_len = strlen(message);
        message[str_len] = '\0';
        //printf("Message from the cliente %s\n", message);
        if(!strcmp(message,"q")||!strcmp(message,"Q"))
			break;
        send(s, message, strlen(message), 0);
        if (strncmp(message, PrefixoMyGet, len_prefixo_my_get)==0) {
            recv(s, buf, BUF_SIZE, 0);
            if(strncmp(buf,"OK:",3)==0){
                int file_size = 0;
                sscanf(buf, "OK:%d\n", &file_size);
                char *filename = message + len_prefixo_my_get;
                filename[strlen(filename) - 1] = '\0';
                int bytes;
                FILE *fp;
                char file_message[BUF_SIZE];
                fp = fopen(filename, "w");
                int size_file_message_recv = 0;
                int total = 0;
                
                while (file_size > 0)
                {
                    bytes = 0;
                    bytes = recv(s, file_message, BUF_SIZE, 0);
                    fwrite(file_message, 1, bytes, fp);
                    file_size = file_size - bytes;
                }
                fclose(fp);
            }else{
                printf("%s\n",buf);
            }
        }
        else if (verificar_prefixo(message, PrefixoMyLastAccess)) {
            bytes = recv(s, buf, BUF_SIZE, 0);
            if(bytes<0){
                exit(0);
            }
            str_len = strlen(buf);
            buf[str_len] = '\0';
            printf("Message from the server : %s \n",buf);
            memset(buf,0,BUF_SIZE);
        }
        else{
            bytes = recv(s, buf, BUF_SIZE, 0);
            if(bytes<0){
                exit(0);
            }
            str_len = strlen(buf);
            buf[str_len] = 0;
            printf("Message from the server : %s \n",buf);
            memset(buf,0,BUF_SIZE);
        }
    }
}



