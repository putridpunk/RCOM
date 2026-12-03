# Lab 2 – Experiência 3: Configurar um router em Linux

Bancada 9 (Y = 9) · 3 de dezembro de 2026

## Arquitetura da rede

O tux94 passa a ter uma interface em cada bridge e funciona como router entre as duas sub-redes: a `if_e2` (172.16.90.254) fica na bridge90, junto do tux93, e a `if_e1` (172.16.91.253) fica na bridge91, junto do tux92. O tux93 e o tux92 usam o tux94 como gateway para chegar à outra sub-rede.

```
     tux93                          tux94 (router)                         tux92
172.16.90.1/24        172.16.90.254/24      172.16.91.253/24        172.16.91.1/24
    if_e2                   if_e2                 if_e1                  if_e2
      |                       |                     |                      |
   ether5                  ether4                ether6                 ether3
+-----+-----------------------+-----+    +----------+----------------------+-----+
|     bridge90 · 172.16.90.0/24     |    |      bridge91 · 172.16.91.0/24        |
+-----------------------------------+    +---------------------------------------+
                               Switch MikroTik
```

| Máquina | Interface | Endereço IP | Endereço MAC | Porta do switch | Bridge |
| --- | --- | --- | --- | --- | --- |
| tux93 | if_e2 | 172.16.90.1/24 | ec:75:0c:c2:3c:7f | ether5 | bridge90 |
| tux94 | if_e2 | 172.16.90.254/24 | ec:75:0c:c2:31:93 | ether4 | bridge90 |
| tux94 | if_e1 | 172.16.91.253/24 | ec:75:0c:c2:26:42 | ether6 | bridge91 |
| tux92 | if_e2 | 172.16.91.1/24 | ec:75:0c:c2:32:14 | ether3 | bridge91 |

## Objetivos

- Transformar um computador Linux (tux94) num router, com uma interface em cada sub-rede e o encaminhamento IP ativo.
- Configurar rotas estáticas no tux93 e no tux92 para que comuniquem através do tux94.
- Observar, nas capturas dos dois lados do router, as mensagens ARP e ICMP e os endereços que mudam em cada salto.

## Principais comandos de configuração

### Switch MikroTik

```text
/interface bridge port remove [find interface=ether6]
/interface bridge port add bridge=bridge91 interface=ether6
/interface bridge port print brief
```

### tux94 (router)

```bash
sudo ifconfig if_e1 up
sudo ifconfig if_e1 172.16.91.253/24
sudo sysctl net.ipv4.ip_forward=1
sudo sysctl net.ipv4.icmp_echo_ignore_broadcasts=0
sudo iptables -P FORWARD ACCEPT
sudo iptables -F FORWARD
```

Os comandos `iptables` são necessários nestas máquinas porque o Docker está instalado e define a política da cadeia FORWARD como DROP, o que impediria o encaminhamento.

### tux93 e tux92 (rotas estáticas)

```bash
# tux93
sudo route add -net 172.16.91.0/24 gw 172.16.90.254

# tux92
sudo route add -net 172.16.90.0/24 gw 172.16.91.253
```

### Tabelas de encaminhamento (`route -n`)

tux93:

```text
Destination     Gateway         Genmask         Flags Metric Ref    Use Iface
0.0.0.0         10.227.20.254   0.0.0.0         UG    0      0        0 if_mng
10.227.20.0     0.0.0.0         255.255.255.0   U     0      0        0 if_mng
169.254.0.0     0.0.0.0         255.255.0.0     U     1000   0        0 if_mng
172.16.90.0     0.0.0.0         255.255.255.0   U     0      0        0 if_e2
172.16.91.0     172.16.90.254   255.255.255.0   UG    0      0        0 if_e2
172.17.0.0      0.0.0.0         255.255.0.0     U     0      0        0 docker0
```

tux94:

```text
Destination     Gateway         Genmask         Flags Metric Ref    Use Iface
0.0.0.0         10.227.20.254   0.0.0.0         UG    0      0        0 if_mng
10.227.20.0     0.0.0.0         255.255.255.0   U     0      0        0 if_mng
169.254.0.0     0.0.0.0         255.255.0.0     U     1000   0        0 if_mng
172.16.90.0     0.0.0.0         255.255.255.0   U     0      0        0 if_e2
172.16.91.0     0.0.0.0         255.255.255.0   U     0      0        0 if_e1
172.17.0.0      0.0.0.0         255.255.0.0     U     0      0        0 docker0
```

tux92:

```text
Destination     Gateway         Genmask         Flags Metric Ref    Use Iface
0.0.0.0         10.227.20.254   0.0.0.0         UG    0      0        0 if_mng
10.227.20.0     0.0.0.0         255.255.255.0   U     0      0        0 if_mng
169.254.0.0     0.0.0.0         255.255.0.0     U     1000   0        0 if_mng
172.16.90.0     172.16.91.253   255.255.255.0   UG    0      0        0 if_e2
172.16.91.0     0.0.0.0         255.255.255.0   U     0      0        0 if_e2
172.17.0.0      0.0.0.0         255.255.0.0     U     0      0        0 docker0
```

### Capturas

```bash
# Passos 5-7 (tux93)
sudo tcpdump -i if_e2 -w exp3_1_tux93.pcap &
ping -c 3 172.16.90.254
ping -c 3 172.16.91.253
ping -c 3 172.16.91.1
sudo pkill tcpdump

# Passos 8-11: limpar ARP nos três tux e capturar nas duas interfaces do tux94
sudo ip neigh flush dev if_e1; sudo ip neigh flush dev if_e2     # tux94
sudo ip neigh flush dev if_e2                                    # tux93 e tux92
sudo tcpdump -i if_e2 -w exp3_2_tux94_e2.pcap &                  # tux94
sudo tcpdump -i if_e1 -w exp3_2_tux94_e1.pcap &                  # tux94
ping -c 10 172.16.91.1                                           # tux93
sudo pkill tcpdump                                               # tux94
```

## Registos relevantes e análise

### Pings a partir do tux93 (`exp3_1_tux93.pcap`)

| Destino | Respostas | TTL da resposta | MAC de destino dos pedidos |
| --- | --- | --- | --- |
| 172.16.90.254 (tux94, if_e2) | 3/3 | 64 | ec:75:0c:c2:31:93 |
| 172.16.91.253 (tux94, if_e1) | 3/3 | 64 | ec:75:0c:c2:31:93 |
| 172.16.91.1 (tux92) | 3/3 | 63 | ec:75:0c:c2:31:93 |

Todos os pedidos saem do tux93 para o mesmo MAC, o da `if_e2` do tux94, mesmo quando o IP de destino pertence à outra sub-rede. A interface 172.16.91.253 responde com TTL 64 porque é o próprio tux94 que responde, sem encaminhar. Só as respostas do tux92 chegam com TTL 63, porque atravessaram o router. O RTT médio até ao tux92 foi de 0,48 ms, cerca do dobro do RTT até ao tux94 (0,29 ms na Experiência 1).

### Capturas simultâneas nas duas interfaces do tux94 (`exp3_2_tux94_e2.pcap` e `exp3_2_tux94_e1.pcap`)

Depois de limpar as tabelas ARP nos três tux, o tux93 executou `ping -c 10 172.16.91.1`. As duas capturas decorreram ao mesmo tempo, entre as 10:07:13 e as 10:07:22, e registaram os 10 pedidos e as 10 respostas em ambas as interfaces.

Primeiro pedido (seq 1), pela ordem em que aconteceu:

| Hora | Interface do tux94 | Trama | MAC origem → MAC destino | Conteúdo |
| --- | --- | --- | --- | --- |
| 13,330496 | if_e2 | ARP request (60 B) | ec:75:0c:c2:3c:7f → ff:ff:ff:ff:ff:ff | Quem tem 172.16.90.254? Diz a 172.16.90.1 |
| 13,330535 | if_e2 | ARP reply (42 B) | ec:75:0c:c2:31:93 → ec:75:0c:c2:3c:7f | 172.16.90.254 está em ec:75:0c:c2:31:93 |
| 13,330680 | if_e2 | ICMP echo request, TTL 64 | ec:75:0c:c2:3c:7f → ec:75:0c:c2:31:93 | 172.16.90.1 → 172.16.91.1 |
| 13,330715 | if_e1 | ARP request (42 B) | ec:75:0c:c2:26:42 → ff:ff:ff:ff:ff:ff | Quem tem 172.16.91.1? Diz a 172.16.91.253 |
| 13,330893 | if_e1 | ARP reply (60 B) | ec:75:0c:c2:32:14 → ec:75:0c:c2:26:42 | 172.16.91.1 está em ec:75:0c:c2:32:14 |
| 13,330908 | if_e1 | ICMP echo request, TTL 63 | ec:75:0c:c2:26:42 → ec:75:0c:c2:32:14 | 172.16.90.1 → 172.16.91.1 |
| 13,331105 | if_e1 | ICMP echo reply, TTL 64 | ec:75:0c:c2:32:14 → ec:75:0c:c2:26:42 | 172.16.91.1 → 172.16.90.1 |
| 13,331124 | if_e2 | ICMP echo reply, TTL 63 | ec:75:0c:c2:31:93 → ec:75:0c:c2:3c:7f | 172.16.91.1 → 172.16.90.1 |

Observações:

- **Duas resoluções ARP, uma em cada sub-rede.** O tux93 pergunta o MAC do seu gateway (172.16.90.254), não o do tux92. O tux94 só pergunta o MAC do tux92 quando tem de encaminhar o primeiro pacote, pela `if_e1`. Os pedidos ARP em broadcast nunca passam de uma sub-rede para a outra.
- **ARP de confirmação.** Cerca de 5 s depois, aparecem pedidos ARP unicast (tux94 → tux93 às 18,334 e tux92 → tux94 às 18,635). São verificações das entradas em cache, enviadas diretamente para o MAC conhecido.
- **Encaminhamento.** Nos pings seguintes, o tux94 reencaminha cada pedido cerca de 20 µs depois de o receber. O primeiro demorou 0,23 ms, porque teve de esperar pela resposta ARP do tux92.
- **TTL.** Os pedidos chegam à `if_e2` com TTL 64 e saem pela `if_e1` com TTL 63. As respostas fazem o percurso inverso, de 64 para 63.

## Respostas às questões

**Que rotas existem nos tux? Qual é o seu significado?**

Cada tux tem uma rota direta (flag `U`, gateway 0.0.0.0) para cada sub-rede a que está ligado, criada automaticamente quando se atribui o endereço à interface. O tux94 tem duas, 172.16.90.0/24 pela `if_e2` e 172.16.91.0/24 pela `if_e1`, e por isso consegue entregar pacotes nas duas redes. O tux93 e o tux92 têm, além da rota direta, uma rota estática (flag `UG`) para a outra sub-rede, cujo próximo salto é o tux94: 172.16.91.0/24 via 172.16.90.254 no tux93 e 172.16.90.0/24 via 172.16.91.253 no tux92. As restantes rotas (rota predefinida e 10.227.20.0/24 pela `if_mng`, 169.254.0.0/16 e 172.17.0.0/16 do Docker) não intervêm nesta experiência.

**Que informação contém uma entrada da tabela de encaminhamento?**

- **Destination e Genmask:** a rede de destino e a respetiva máscara. O kernel escolhe a entrada com o prefixo mais longo que contém o IP de destino.
- **Gateway:** o próximo salto. 0.0.0.0 significa que o destino está diretamente ligado.
- **Flags:** `U` (rota ativa), `G` (usa gateway), `H` (destino é um host).
- **Metric:** o custo da rota, usado para desempatar entre rotas equivalentes.
- **Ref e Use:** contadores de referências e de utilizações.
- **Iface:** a interface por onde o pacote sai.

**Que mensagens ARP e respetivos endereços MAC se observam e porquê?**

Com as tabelas ARP limpas, observam-se dois pares ARP, um em cada lado do router. Na bridge90, o tux93 (ec:75:0c:c2:3c:7f) envia um ARP request em broadcast a perguntar pelo MAC de 172.16.90.254, porque a tabela de encaminhamento indica o tux94 como próximo salto. O tux94 responde em unicast com o MAC da `if_e2` (ec:75:0c:c2:31:93). Na bridge91, o tux94 (`if_e1`, ec:75:0c:c2:26:42) envia um ARP request em broadcast a perguntar pelo MAC de 172.16.91.1, e o tux92 responde com ec:75:0c:c2:32:14. Cada máquina só resolve endereços da sua própria sub-rede: o tux93 nunca fica a conhecer o MAC do tux92.

**Que pacotes ICMP se observam e porquê?**

Observam-se ICMP Echo Request (tipo 8) do tux93 para o tux92 e ICMP Echo Reply (tipo 0) do tux92 para o tux93. Cada pacote aparece duas vezes nas capturas do tux94, uma em cada interface, porque o router o recebe por uma e o reencaminha pela outra. Antes da configuração das rotas e do encaminhamento, estes pings não tinham resposta.

**Quais são os endereços IP e MAC associados aos pacotes ICMP e porquê?**

Os endereços IP mantêm-se de ponta a ponta: os pedidos vão sempre de 172.16.90.1 para 172.16.91.1 e as respostas no sentido inverso. Os endereços MAC mudam em cada salto, porque identificam apenas a ligação local:

| Troço | MAC de origem | MAC de destino | TTL |
| --- | --- | --- | --- |
| Pedido, tux93 → tux94 (bridge90) | ec:75:0c:c2:3c:7f (tux93) | ec:75:0c:c2:31:93 (tux94 if_e2) | 64 |
| Pedido, tux94 → tux92 (bridge91) | ec:75:0c:c2:26:42 (tux94 if_e1) | ec:75:0c:c2:32:14 (tux92) | 63 |
| Resposta, tux92 → tux94 (bridge91) | ec:75:0c:c2:32:14 (tux92) | ec:75:0c:c2:26:42 (tux94 if_e1) | 64 |
| Resposta, tux94 → tux93 (bridge90) | ec:75:0c:c2:31:93 (tux94 if_e2) | ec:75:0c:c2:3c:7f (tux93) | 63 |

O router recebe a trama, retira o cabeçalho Ethernet, decrementa o TTL, consulta a tabela de encaminhamento e volta a encapsular o datagrama numa nova trama, com os MACs da ligação de saída.
