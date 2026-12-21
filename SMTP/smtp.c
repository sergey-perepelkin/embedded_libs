#include "w5500.h"
#include "socket.h"
#include "smtp.h"
#include "base64.h"

/*This library is used to send mails through SMTP mail server

EXAMPLE:

int main(void) {

    //Create message
    MakeMIME(sender, recipient, subject, content);

//Start task
    while(1) {
        smtp_routine(SMTP_SOCKET_NUM, mail_server_ip, MAIL_SERVER_PORT);
    }
}

//To start send mail routine, call this method:
send_mail();

*/

uint8_t RX_SMTP_BUF[DATA_BUF_SIZE + 1];
uint8_t TX_SMTP_BUF[DATA_BUF_SIZE];

const char SEND_HELO_COMMAND[]= "HELO localhost";
const char SEND_AUTH_COMMAND[]= "AUTH LOGIN";
const char SEND_DATA_COMMAND[]="DATA";
const char SEND_QUIT_COMMAND[]="QUIT";

uint8_t *smtp_username; //pointer to username
uint8_t *smtp_password; //pointer to password

char mailfrom[64];
char rcptto[64];

u8 MIME[256]={'\0'}, encode[16]={'\0'};

uint8_t SMTP_STATE = smtpidle;

//start mail send mail routine
void send_mail(void) {
        SMTP_STATE = waitfor220;
    }

//Set pointers to smtp mail server credentials
uint8_t set_userpass(uint8_t* user, uint8_t* pass) {
    smtp_username = user;
    smtp_password = pass;
    return 0;
}

void MakeMIME(u8 * sender, u8 * recipient, u8 * subject, u8 * content) {
  if (snprintf(rcptto, sizeof(rcptto), "rcpt to: %s\r\n", recipient) >= sizeof(rcptto) ||
    snprintf(mailfrom, sizeof(mailfrom), "MAIL FROM: %s\r\n", sender) >= sizeof(mailfrom) ||
    snprintf((char*)MIME, sizeof(MIME),
             "From: %s\r\n"
             "To: %s\r\n"
             "Subject: %s\r\n"
             "\r\n%s\r\n"
             "\r\n.",
             sender, recipient, subject, content) >= sizeof(MIME)) {
    return;
    }
}

uint8_t smtp_routine(uint8_t sn, uint8_t* destip, uint16_t destport) {
    uint32_t ret = 1; // return value for SOCK_ERRORs
    uint16_t size = 0, sentsize=0;
    uint16_t any_port = 50000;

    if (SMTP_STATE == smtpidle)
        return 0;

    // Port number for TCP client (will be increased)

    switch(getSn_SR(sn)) {
        case SOCK_ESTABLISHED :
            if(getSn_IR(sn) & Sn_IR_CON) {
            #ifdef _SMTP_DEBUG_
            printf("%d:Connected to - %d.%d.%d.%d : %d\r\n",sn, destip[0], destip[1], destip[2], destip[3], destport);
            #endif
                setSn_IR(sn, Sn_IR_CON);  // this interrupt should be written to the bit cleared to '1'
            }
            if((size = getSn_RX_RSR(sn)) > 0) { // Sn_RX_ RSR: Socket n Received Size Register, Receiving data length
                if(size > DATA_BUF_SIZE) size = DATA_BUF_SIZE; // DATA_BUF_SIZE means user defined buffer size (array)
                ret = recv(sn, RX_SMTP_BUF, size); // Data Receive process (H/W Rx socket buffer -> User's buffer)
                if(ret <= 0) return ret;
                RX_SMTP_BUF[ret] = '\0';
                #ifdef _SMTP_DEBUG_
                printf("%d: RECIEVED: %s \r\n",sn, RX_SMTP_BUF);
                #endif
                if(ret <= 0) return ret; // If the received data length <= 0, receive failed and process end
                sentsize = 0;

                // Data send_mail control
                switch(SMTP_STATE) {
                        case waitfor220:
                        if(strstr((const char *)RX_SMTP_BUF,"220")!=NULL) {
                            strcpy((char*)TX_SMTP_BUF,SEND_HELO_COMMAND);
                            SMTP_STATE=waitforHELO250;
                        }
                        break;

                        case waitforHELO250:
                        if(strstr((char *)RX_SMTP_BUF,"250")!=NULL) {
                            strcpy((char*)TX_SMTP_BUF,SEND_AUTH_COMMAND);
                            SMTP_STATE=waitforAUTH334;
                        }
                        break;

                        case waitforAUTH334:
                        if(strstr((char *)RX_SMTP_BUF,"334")!=NULL) {
                            base64_encode(smtp_username, strlen((char *)smtp_username),
                                          (char *)TX_SMTP_BUF);
                            SMTP_STATE=waitforuser334;
                        }
                        break;

                        case waitforuser334:
                        if(strstr((const char *)RX_SMTP_BUF,"334")!=NULL) {
                            base64_encode(smtp_password,  strlen((char *)smtp_password),(char*)TX_SMTP_BUF);
                            SMTP_STATE=waitforpassword235;
                        }
                        break;

                        case waitforpassword235:
                        if(strstr((const char *)RX_SMTP_BUF,"235")!=NULL) {
                            strcpy((char*)TX_SMTP_BUF,mailfrom);
                            SMTP_STATE=waitforsend250;
                        }
                        break;

                        case waitforsend250:
                        if(strstr((const char *)RX_SMTP_BUF,"250")!=NULL) {
                            strcpy((char*)TX_SMTP_BUF,rcptto);
                            SMTP_STATE=waitforrcpt250;
                        }
                        break;

                        case waitforrcpt250:
                        if(strstr((const char *)RX_SMTP_BUF,"250")!=NULL) {
                        strcpy((char*)TX_SMTP_BUF,SEND_DATA_COMMAND);
                            SMTP_STATE=waitfordate354;
                        }
                        break;

                        case waitfordate354:
                        if(strstr((const char *)RX_SMTP_BUF,"354")!=NULL) {
                            strcpy((char*)TX_SMTP_BUF,(char*)MIME);
                            SMTP_STATE=waitformime250;
                        }
                        break;

                        case waitformime250:
                        if(strstr((const char *)RX_SMTP_BUF,"250")!=NULL) {
                            strcpy((char*)TX_SMTP_BUF,SEND_QUIT_COMMAND);
                            SMTP_STATE=smtpidle;
                        }
                        break;

                        default:
                        memset(TX_SMTP_BUF,0,sizeof(TX_SMTP_BUF));
                        SMTP_STATE=smtpidle;
                    }

                strcat((char*)TX_SMTP_BUF,"\r\n");
                size=strlen((const char*)(TX_SMTP_BUF));
                while(size != sentsize) {
                    // Data send process (User's buffer -> Destination through H/W Tx socket buffer)
                    ret = send(sn, TX_SMTP_BUF+sentsize, size-sentsize);
                    #ifdef _SMTP_DEBUG_
                    printf("%d: SENT: %s \r\n",sn, TX_SMTP_BUF);
                    #endif
                    if(ret < 0) { // Send Error occurred (sent data length < 0)
                        close(sn); // socket close
                        return ret;
                    }
                    sentsize += ret; // Don't care SOCKERR_BUSY, because it is zero.
                }
             }
             break;

        case SOCK_CLOSE_WAIT :
            if((ret=disconnect(sn)) != SOCK_OK) return ret;

        case SOCK_INIT :
            if( (ret = connect(sn, destip, destport)) != SOCK_OK) return ret;

        case SOCK_CLOSED:
            close(sn);
            if((ret=socket(sn, Sn_MR_TCP, any_port++, 0x00)) != sn) return ret;

        default:
            break;
   }
   return ret;
}
