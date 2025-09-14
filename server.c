#include<sys/types.h>
#include<sys/fcntl.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<netdb.h>
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<pthread.h>
#include<time.h>
#include<sys/stat.h>

#define SERVER_PORT 12345
#define BUF_SIZE 1024
#define QUEUE_SIZE 10


const char* Indefinido = "Comando não encontrado\n";
const char* pathnotfound = "caminho não encontrado\n";
const char* confirmacao = "OK:";
const char* prefixo = "MyGet";

void *connection_handler(void* sa);

void fatal(char *string)
{
    printf("%s\n", string);
}

int main(int argc, char *argv[]){
    int s,b,l,sa,on=1, len;
    char* message = "Bem vindo ao servidor\n";
    struct sockaddr_in channel,client;
    memset(&channel, 0, sizeof(channel));
    channel.sin_family=AF_INET;
    channel.sin_addr.s_addr=htonl(INADDR_ANY);
    channel.sin_port = htons(SERVER_PORT);

    s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(s<0) fatal("socket failed");
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,(char*)&on, sizeof(on));

    b=bind(s,(struct sockaddr *)&channel, sizeof(channel));
    if(b<0) fatal("bind failed");

    l=listen(s,QUEUE_SIZE);
    if(l<0) fatal("listen failed");

    printf("esperando por coneccoes\n");
    len = sizeof(struct sockaddr_in);
   
    while(1){
        sa = accept(s,(struct  sockaddr *)&client, (socklen_t*)&len);
        if(sa<0) fatal("accept failed");
        fatal("coneccao aceita");
        send(sa,message,strlen(message),0);
        pthread_t thread_id;
        if(pthread_create(&thread_id, NULL, connection_handler, (void*)&sa)<0){
            fatal("a thread nao pode ser criada");
            return 1;
        }
    }
    return 0;
}

void *connection_handler(void* pclient){
    int client_socket = *((int*) pclient);
    char buf[BUF_SIZE],mensagemconfirmacao[BUF_SIZE];
    int bytes, msgsize, tamanhoarquivo,blocksarquivo,offsetarquivo,primeiro=1;
    FILE *fd;
    size_t len_prefixo = strlen(prefixo);
    struct tm *info_tempo;
    time_t tempo_bruto;
    char ultimoacesso[80];
    struct  stat st;

    while((bytes = recv(client_socket,buf, BUF_SIZE,0))>0){
        msgsize = strlen(buf);
        buf[msgsize] = '\0';
        printf("cliente %d me mandou:%s \n",client_socket, buf);

        if(strcmp(buf,"MyLastAccess\n") == 0){
            if(primeiro){
                send(client_socket,"null", sizeof("null"),0);
            }
            else send(client_socket,ultimoacesso,strlen(ultimoacesso),0);
        }
        else if(strncmp(buf,prefixo, len_prefixo) == 0){
            char *path = buf + len_prefixo;
            int pacotes=0;
            path[strlen(path)-1]='\0';
            FILE *fd = fopen(path,"rb");
            if(fd != NULL){
                stat(path,&st);
                tamanhoarquivo = st.st_size; 
                memset(mensagemconfirmacao,0,BUF_SIZE);
                snprintf(mensagemconfirmacao,sizeof(mensagemconfirmacao),"%s%d\n",confirmacao,tamanhoarquivo);
                send(client_socket,mensagemconfirmacao,sizeof(mensagemconfirmacao),0);
                memset(buf,0,BUF_SIZE);
                while((bytes=fread(buf,1,BUF_SIZE,fd))>0){
                    send(client_socket,buf,bytes,0);
                    pacotes++;
                    printf("Cliente %d: recebendo Pacote %d Bytes:%d\n",client_socket, pacotes, bytes);
                    memset(buf,0,BUF_SIZE);
                }
               fclose(fd);
            }
            else{
                 send(client_socket,pathnotfound,strlen(pathnotfound),0);
            }
        }
        else{
            send(client_socket, buf, strlen(buf),0);
        }
        memset(buf,0,BUF_SIZE);
        primeiro = 0 ;
        time(&tempo_bruto);
        info_tempo = localtime(&tempo_bruto);
        strftime(ultimoacesso, sizeof(ultimoacesso), "%d/%m/%Y -- %H/%M:%S", info_tempo);
    }
    if(bytes == 0){
        printf("cliente %d desconectado\n",client_socket);
        fflush(stdout);
    }
    if(bytes < 0) printf("cliente %d recv error\n", client_socket);
    close(client_socket);
}






