# Lab 2 – Experiência 1: Configurar uma rede IP

Bancada 9 (Y = 9) · 3 de dezembro de 2026

## Arquitetura da rede

Dois computadores, tux93 e tux94, ligados ao mesmo switch MikroTik e configurados na mesma sub-rede IP, 172.16.90.0/24. O switch funciona como uma única LAN: todas as portas pertencem à bridge predefinida, pelo que as duas máquinas partilham o mesmo domínio de broadcast.

```
        tux93                         tux94
   172.16.90.1/24               172.16.90.254/24
   ec:75:0c:c2:3c:7f            ec:75:0c:c2:31:93
        |                              |
      if_e2                          if_e2
        |                              |
+-------+------------------------------+-------+
|                 Switch MikroTik              |
|            LAN 172.16.90.0/24                |
+----------------------------------------------+
```

| Máquina | Interface | Endereço IP | Endereço MAC |
| --- | --- | --- | --- |
| tux93 | if_e2 | 172.16.90.1/24 | ec:75:0c:c2:3c:7f |
| tux94 | if_e2 | 172.16.90.254/24 | ec:75:0c:c2:31:93 |

As máquinas têm também a interface de gestão `if_mng` (10.227.20.93 e 10.227.20.94), usada apenas para acesso remoto.

## Objetivos

- Configurar endereços IP em duas máquinas Linux e verificar a conectividade entre elas.
- Consultar e manipular as tabelas de encaminhamento e ARP.
- Capturar e analisar com o Wireshark/tcpdump as tramas ARP e ICMP geradas por um `ping`.

## Principais comandos de configuração

```bash
# tux93
sudo ifconfig if_e2 up
sudo ifconfig if_e2 172.16.90.1/24

# tux94
sudo ifconfig if_e2 up
sudo ifconfig if_e2 172.16.90.254/24

# em cada tux: endereços, rotas e tabela ARP
ifconfig if_e2
route -n
arp -a

# tux93: apagar a entrada ARP do tux94 e capturar o ping
sudo arp -d 172.16.90.254
sudo tcpdump -i if_e2 -w exp1_tux93.pcap &
sleep 1
ping -c 5 172.16.90.254
sudo pkill tcpdump
```

Tabela de encaminhamento do tux94 (`route -n`):

```text
Destination     Gateway         Genmask         Flags Metric Ref    Use Iface
0.0.0.0         10.227.20.254   0.0.0.0         UG    0      0        0 if_mng
10.227.20.0     0.0.0.0         255.255.255.0   U     0      0        0 if_mng
169.254.0.0     0.0.0.0         255.255.0.0     U     1000   0        0 if_mng
172.16.90.0     0.0.0.0         255.255.255.0   U     0      0        0 if_e2
172.17.0.0      0.0.0.0         255.255.0.0     U     0      0        0 docker0
```

A entrada `172.16.90.0` foi criada automaticamente pelo `ifconfig`: a sub-rede está diretamente ligada à `if_e2`, sem gateway (Gateway 0.0.0.0, flag `U`). A rota predefinida (`UG`) envia o restante tráfego pela rede de gestão.

Tabela ARP do tux93 depois do ping (`arp -a`, excerto; as restantes entradas são da rede de gestão, `if_mng`):

```text
? (172.16.90.254) at ec:75:0c:c2:31:93 [ether] on if_e2
tux94.netlab.fe.up.pt (10.227.20.94) at 5c:f9:dd:70:98:77 [ether] on if_mng
_gateway (10.227.20.254) at e4:8d:8c:20:25:c8 [ether] on if_mng
```

A entrada 172.16.90.254 → ec:75:0c:c2:31:93 foi apagada com `arp -d` e voltou a ser aprendida pela troca ARP do ping. O tux94 aparece duas vezes, com MACs diferentes, porque cada interface (if_e2 e if_mng) tem o seu próprio endereço.

## Registos relevantes e análise

Captura `exp1_tux93.pcap`, feita no tux93 (`if_e2`) depois de `arp -d 172.16.90.254`, durante `ping -c 5 172.16.90.254` (13 tramas):

| # | Tempo (s) | Comp. (bytes) | MAC destino | MAC origem | Conteúdo |
| --- | --- | --- | --- | --- | --- |
| 1 | 0,000000 | 60 | 01:80:c2:00:00:00 | c4:ad:34:1c:95:cc | STP (switch) |
| 2 | 0,868669 | 42 | ff:ff:ff:ff:ff:ff | ec:75:0c:c2:3c:7f | ARP request: quem tem 172.16.90.254? Diz a 172.16.90.1 |
| 3 | 0,868881 | 60 | ec:75:0c:c2:3c:7f | ec:75:0c:c2:31:93 | ARP reply: 172.16.90.254 está em ec:75:0c:c2:31:93 |
| 4 | 0,868891 | 98 | ec:75:0c:c2:31:93 | ec:75:0c:c2:3c:7f | ICMP echo request 172.16.90.1 → 172.16.90.254, seq 1 |
| 5 | 0,869091 | 98 | ec:75:0c:c2:3c:7f | ec:75:0c:c2:31:93 | ICMP echo reply 172.16.90.254 → 172.16.90.1, seq 1 |
| 6–7 | 1,913 | 98 | — | — | Echo request/reply, seq 2 |
| 8 | 2,002 | 60 | 01:80:c2:00:00:00 | c4:ad:34:1c:95:cc | STP (switch) |
| 9–10 | 2,937 | 98 | — | — | Echo request/reply, seq 3 |
| 11–12 | 3,961 | 98 | — | — | Echo request/reply, seq 4 |
| 13 | 4,004 | 60 | 01:80:c2:00:00:00 | c4:ad:34:1c:95:cc | STP (switch) |

Campos das tramas ARP:

| Campo | ARP request (trama 2) | ARP reply (trama 3) |
| --- | --- | --- |
| MAC de destino (Ethernet) | ff:ff:ff:ff:ff:ff | ec:75:0c:c2:3c:7f |
| MAC de origem (Ethernet) | ec:75:0c:c2:3c:7f | ec:75:0c:c2:31:93 |
| Operação | 1 (request) | 2 (reply) |
| Sender MAC / IP | ec:75:0c:c2:3c:7f / 172.16.90.1 | ec:75:0c:c2:31:93 / 172.16.90.254 |
| Target MAC / IP | 00:00:00:00:00:00 / 172.16.90.254 | ec:75:0c:c2:3c:7f / 172.16.90.1 |

Observações:

- **ARP antes do primeiro ping.** Como a entrada tinha sido apagada, o primeiro echo request só sai depois da resposta ARP (trama 4, 10 µs após a trama 3). Os pings seguintes já não geram ARP, porque o MAC ficou em cache.
- **Tempo de resposta.** O tux94 respondeu ao ARP em 0,21 ms. O primeiro ping teve o RTT mais alto (0,454 ms contra 0,288 ms nos seguintes), por incluir essa resolução.
- **Comprimentos.** As tramas ICMP têm 98 bytes (14 de cabeçalho Ethernet e 84 do datagrama IP, campo Total Length). O ARP request tem 42 bytes porque foi capturado no emissor, antes de a placa de rede acrescentar o enchimento. O ARP reply e as tramas STP chegam com o mínimo Ethernet de 60 bytes (sem FCS).
- **Pacote em falta.** O ping recebeu 5 respostas, mas a captura só regista 4 pares, porque o `tcpdump` foi terminado logo a seguir ao ping, antes de gravar o último par.


## Respostas às questões

**O que são os pacotes ARP e para que servem?**

O ARP (Address Resolution Protocol) traduz um endereço IP num endereço MAC dentro da mesma rede local. Antes de enviar um datagrama IP para 172.16.90.254, o tux93 precisa do MAC do destino para construir a trama Ethernet. Se não o tiver em cache, envia um ARP request e guarda a resposta na tabela ARP (`arp -a`).

**Quais são os endereços MAC e IP dos pacotes ARP e porquê?**

O pedido vai para o MAC de broadcast ff:ff:ff:ff:ff:ff, porque o emissor ainda não conhece o MAC do destino e todas as máquinas da LAN têm de o receber. Leva o IP e o MAC do tux93 como sender, o IP 172.16.90.254 como target e o target MAC a zeros (desconhecido). A resposta é enviada em unicast diretamente para o tux93 (ec:75:0c:c2:3c:7f), com o MAC do tux94 (ec:75:0c:c2:31:93) no campo sender, que é a informação pedida. É exatamente o que mostram as tramas 2 e 3 da captura.

**Que pacotes são gerados pelo comando ping?**

O `ping` gera pacotes ICMP Echo Request (tipo 8), aos quais o destino responde com ICMP Echo Reply (tipo 0). Se o MAC do destino não estiver em cache, o primeiro pedido é precedido por uma troca ARP.

**Quais são os endereços MAC e IP dos pacotes de ping?**

Os pedidos têm origem 172.16.90.1 / ec:75:0c:c2:3c:7f e destino 172.16.90.254 / ec:75:0c:c2:31:93; as respostas têm os endereços trocados. Como as duas máquinas estão na mesma sub-rede, a trama vai diretamente para o MAC do destino final, sem passar por nenhum router.

**Como determinar se uma trama Ethernet recebida é ARP, IP ou ICMP?**

Pelo campo EtherType do cabeçalho Ethernet: 0x0806 indica ARP e 0x0800 indica IPv4. Dentro de um datagrama IPv4, o campo Protocol do cabeçalho IP indica o protocolo transportado: 1 corresponde a ICMP (6 seria TCP e 17 UDP). No Wireshark estes campos aparecem em "Ethernet II → Type" e "Internet Protocol → Protocol".

**Como determinar o comprimento de uma trama recebida?**

O Wireshark mostra-o no campo "Frame Length" (coluna Length). Também se pode obter pelo cabeçalho IP (campo Total Length, 84 bytes no ping) somando os 14 bytes do cabeçalho Ethernet, o que dá os 98 bytes observados. As tramas ARP têm 42 bytes quando são capturadas no emissor e 60 bytes quando chegam pela rede, porque o mínimo Ethernet obriga a acrescentar enchimento (padding).

**O que é a interface de loopback e qual é a sua importância?**

A interface `lo` (127.0.0.1/8) é uma interface virtual que entrega os pacotes à própria máquina sem passar por nenhuma placa de rede. Permite que aplicações locais comuniquem entre si por TCP/IP e serve para testar a pilha de protocolos independentemente do hardware. É também por ela que passam as respostas de uma máquina aos seus próprios pings em broadcast, razão pela qual não aparecem nas capturas da `if_e2`.
