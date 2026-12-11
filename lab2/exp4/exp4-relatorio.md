# Experiência 4 — Configurar um router comercial e implementar NAT

Bancada 9 · 10/12/2026

## Objetivos e arquitetura da rede

A experiência liga as redes da bancada 9 (172.16.90.0/24 e 172.16.91.0/24) à rede do laboratório (172.16.1.0/24) através de um router comercial MikroTik (RC) com NAT. Estuda também o encaminhamento com e sem ICMP Redirect.

Objetivos:

- configurar o RC (endereços, rotas estáticas e NAT) e as rotas nos tux;
- verificar que o tux93 alcança todas as interfaces do tux94, do tux92 e do RC;
- observar o percurso dos pacotes do tux92 para o tux93 com e sem aceitação de ICMP Redirect;
- comparar o acesso ao servidor FTP (172.16.1.10) com NAT ativo e desativado.

O tux94 é o router Linux entre as duas sub-redes da bancada. O RC (MikroTik RB3011UiAS, RouterOS 6.43.16) liga a 172.16.91.0/24 à rede do laboratório. As sub-redes são separadas no switch MikroTik CRS326-24G-2S+ por duas bridges.

```mermaid
flowchart TB
    N90["172.16.90.0/24 · bridge90"]
    N91["172.16.91.0/24 · bridge91"]
    NLAB["172.16.1.0/24 · rede do laboratório (P9.24)"]

    T93["tux93<br/>if_e1 · 172.16.90.1"]
    T94["tux94 (router Linux)<br/>if_e1 · 172.16.90.254<br/>if_e2 · 172.16.91.253"]
    T92["tux92<br/>if_e2 · 172.16.91.1"]
    RC["RC (MikroTik RB3011)<br/>ether2 · 172.16.91.254<br/>ether1 · 172.16.1.91<br/>NAT: masquerade em ether1"]
    LAB["Router do laboratório<br/>172.16.1.254"]
    FTP["Servidor FTP<br/>172.16.1.10"]

    T93 --- N90
    N90 --- T94
    T94 --- N91
    T92 --- N91
    N91 --- RC
    RC --- NLAB
    NLAB --- LAB
    NLAB --- FTP
```

O tux93 só chega à rede 172.16.91.0/24 através do tux94, e às redes externas através do tux94 e do RC.

| Equipamento | Interface | Endereço IP | Endereço MAC | Porta do switch |
| --- | --- | --- | --- | --- |
| tux93 | if_e1 | 172.16.90.1/24 | ec:75:0c:c2:17:7a | ether1 (bridge90) |
| tux94 | if_e1 | 172.16.90.254/24 | ec:75:0c:c2:26:42 | ether2 (bridge90) |
| tux94 | if_e2 | 172.16.91.253/24 | ec:75:0c:c2:31:93 | ether4 (bridge91) |
| tux92 | if_e2 | 172.16.91.1/24 | ec:75:0c:c2:32:14 | ether3 (bridge91) |
| RC | ether2 | 172.16.91.254/24 | 74:4d:28:eb:24:1d | ether5 (bridge91) |
| RC | ether1 | 172.16.1.91/24 | — | P9.24 (rede do laboratório) |

No tux92 foi usada a interface if_e2, porque a if_e1 não estava operacional. Os tux mantêm a rota por omissão pela interface de gestão if_mng (10.227.20.254). Por isso, as rotas para as redes da experiência são específicas, e não rotas por omissão.

## Principais comandos de configuração

Os tux foram configurados com o utilizador netedu e sudo. O switch e o RC foram configurados pela consola série (GTKterm, 115200 bps), e o RC também por MAC-Telnet a partir do switch.

**Switch (bridges)**

```
/interface bridge add name=bridge90
/interface bridge add name=bridge91
/interface bridge port remove [find interface=ether1]   (idem ether2..ether5)
/interface bridge port add bridge=bridge90 interface=ether1
/interface bridge port add bridge=bridge90 interface=ether2
/interface bridge port add bridge=bridge91 interface=ether3
/interface bridge port add bridge=bridge91 interface=ether4
/interface bridge port add bridge=bridge91 interface=ether5
```

**tux94 (router Linux)**

```
sudo ifconfig if_e1 172.16.90.254/24
sudo ifconfig if_e2 172.16.91.253/24
sudo sysctl net.ipv4.ip_forward=1
sudo sysctl net.ipv4.icmp_echo_ignore_broadcasts=0
sudo iptables -P FORWARD ACCEPT
sudo iptables -F FORWARD
sudo route add -net 172.16.1.0/24 gw 172.16.91.254
```

**tux93 e tux92**

```
# tux93
sudo ifconfig if_e1 172.16.90.1/24
sudo route add -net 172.16.91.0/24 gw 172.16.90.254
sudo route add -net 172.16.1.0/24 gw 172.16.90.254

# tux92
sudo ifconfig if_e2 172.16.91.1/24
sudo route add -net 172.16.90.0/24 gw 172.16.91.253 dev if_e2
sudo route add -net 172.16.1.0/24 gw 172.16.91.254 dev if_e2
```

**RC (MikroTik)**

```
/system reset-configuration
/system identity set name=RC
/interface list member add list=LAN interface=ether2
/interface bridge port remove [find interface=ether2]
/ip dhcp-client remove [find interface=ether1]
/ip address add address=172.16.1.91/24 interface=ether1
/ip address add address=172.16.91.254/24 interface=ether2
/ip route add dst-address=0.0.0.0/0 gateway=172.16.1.254
/ip route add dst-address=172.16.90.0/24 gateway=172.16.91.253
/ip firewall nat print
  0 chain=srcnat action=masquerade out-interface-list=WAN
```

A regra de NAT 0 vem da configuração por omissão e aplica-se ao tráfego que sai pela ether1 (lista WAN). Foi desativada com `/ip firewall nat disable 0` e reativada com `/ip firewall nat enable 0`.

**Estudo do ICMP Redirect (tux92)**

```
sudo sysctl -w net.ipv4.conf.if_e2.accept_redirects=0
sudo sysctl -w net.ipv4.conf.all.accept_redirects=0
sudo route del -net 172.16.90.0/24 gw 172.16.91.253
sudo route add -net 172.16.90.0/24 gw 172.16.91.254   # via RC

# sem rota específica, redirects aceites
sudo route add -net 172.16.0.0/16 gw 172.16.91.254
sudo sysctl -w net.ipv4.conf.if_e2.accept_redirects=1
sudo sysctl -w net.ipv4.conf.all.accept_redirects=1
sudo ip route flush cache
```

No segundo caso foi usada a rota 172.16.0.0/16 em vez de uma rota por omissão. A rota por omissão via if_mng tem prioridade e levaria os pacotes para fora da bancada.

## Análise dos registos

### Conectividade a partir do tux93

O tux93 obteve resposta de todas as interfaces do tux94, do tux92 e do RC (registo exp4_1). Todos os pedidos saem com destino MAC ec:75:0c:c2:26:42 (tux94 if_e1), mesmo para as redes 172.16.91.0/24 e 172.16.1.0/24. O TTL das respostas indica o número de routers atravessados.

| Destino | Interface | TTL da resposta | Routers no caminho |
| --- | --- | --- | --- |
| 172.16.90.254 | tux94 if_e1 | 64 | 0 |
| 172.16.91.253 | tux94 if_e2 | 64 | 0 (o próprio tux94 responde) |
| 172.16.91.1 | tux92 if_e2 | 63 | 1 (tux94) |
| 172.16.91.254 | RC ether2 | 63 | 1 (tux94) |
| 172.16.1.91 | RC ether1 | 63 | 1 (tux94) |
| 172.16.1.10 | servidor FTP | 62 | 2 (tux94, RC) |

No registo exp4_tux93_alcance, os pings para 8.8.8.8 e 1.1.1.1 receberam ICMP Destination Unreachable (código 1, host unreachable) enviado por 172.16.1.91. O RC não conseguiu entregar esses pacotes ao próximo salto na rede do laboratório. Este teste não faz parte do guião.

### Percurso tux92 → tux93 via RC, sem aceitar redirects

Com a rota 172.16.90.0/24 via 172.16.91.254 e accept_redirects=0 (registo exp4_viaRC_v2), o percurso é assimétrico:

1. O Echo Request sai do tux92 (ec:75:0c:c2:32:14) para o MAC do RC (74:4d:28:eb:24:1d).
2. O RC reencaminha-o pela mesma interface para o tux94. A partir do 2.º pedido envia um ICMP Redirect (tipo 5, código 1, "redirect for host") com gateway 172.16.91.253.
3. O Echo Reply do tux93 chega diretamente do tux94 (ec:75:0c:c2:31:93), com TTL 63.
4. O tux92 ignora o redirect, e cada um dos pedidos 2 a 5 provoca um novo redirect.

O traceroute confirma os 3 saltos: 172.16.91.254 → 172.16.91.253 → 172.16.90.1. As mensagens Time Exceeded vêm primeiro do RC e depois do tux94, e o destino responde com Port Unreachable (código 3).

### Percurso tux92 → tux93 com redirects aceites

Sem rota específica para 172.16.90.0/24 (apenas 172.16.0.0/16 via RC) e com accept_redirects=1 (registo exp4_redirect_v2):

1. Os pedidos 1 e 2 seguem para o MAC do RC.
2. Após o 2.º pedido, o RC envia um único ICMP Redirect com gateway 172.16.91.253.
3. O tux92 aceita-o: os pedidos 3 a 5 saem diretamente para o MAC do tux94 (ec:75:0c:c2:31:93), e não há mais redirects.

O traceroute passa a mostrar 2 saltos (172.16.91.253 → 172.16.90.1), embora a tabela de encaminhamento continue a apontar para o RC. A rota aprendida por redirect fica na cache de encaminhamento do kernel, e não na tabela mostrada por route -n.

### NAT ativo e desativado

| Situação | Echo Request (tux93) | Echo Reply | Resultado |
| --- | --- | --- | --- |
| NAT ativo (exp4_NAT_on) | 5, origem 172.16.90.1 | 5, origem 172.16.1.10, TTL 62 | 0% de perdas |
| NAT desativado (exp4_NAT_off) | 5, origem 172.16.90.1 | 0 | 100% de perdas, sem mensagens de erro ICMP |

Nos dois casos, o tux93 vê o seu próprio endereço 172.16.90.1. A tradução é feita no RC: com NAT ativo, o servidor recebe os pedidos com origem 172.16.1.91 e responde ao RC, que repõe o destino 172.16.90.1. Sem NAT, o servidor recebe a origem 172.16.90.1 e não tem rota de regresso para essa rede. A resposta perde-se fora da bancada, sem erro ICMP de volta.

## Respostas às questões do guião

### Como configurar uma rota estática num router comercial?

No RouterOS, uma rota estática indica a rede de destino e o próximo salto: `/ip route add dst-address=<rede>/<prefixo> gateway=<IP do próximo salto>`. Nesta experiência foram usadas `dst-address=172.16.90.0/24 gateway=172.16.91.253` (regresso à rede do tux93 via tux94) e `dst-address=0.0.0.0/0 gateway=172.16.1.254` (rota por omissão). Em `/ip route print`, as rotas estáticas aparecem com a flag S e as redes ligadas diretamente com DAC.

### Que percursos seguem os pacotes, com e sem ICMP Redirect ativo, e porquê?

Sem aceitar redirects, os pedidos do tux92 vão sempre ao RC, que os reencaminha para o tux94 pela mesma interface. As respostas voltam diretamente do tux94, porque este está ligado à 172.16.91.0/24. O percurso é assimétrico, com 3 saltos na ida, e o RC envia um redirect por pacote.

Com redirects aceites, o RC deteta que o próximo salto (172.16.91.253) está na mesma sub-rede da origem e envia um ICMP Redirect. O tux92 guarda essa rota para o host 172.16.90.1, e os pacotes seguintes vão diretamente ao tux94, com 2 saltos. Os registos mostram um único redirect, seguido de pedidos com destino MAC ec:75:0c:c2:31:93.

### Como configurar NAT num router comercial?

No RouterOS, o NAT de origem é uma regra na cadeia srcnat com a ação masquerade, aplicada à interface de saída: `/ip firewall nat add chain=srcnat action=masquerade out-interface=ether1`. A configuração por omissão do RC já incluía a regra equivalente com `out-interface-list=WAN`. Uma regra é ligada e desligada com `/ip firewall nat enable|disable <n>`.

### O que faz o NAT?

O NAT traduz os endereços privados da bancada (172.16.90.0/24 e 172.16.91.0/24) para o endereço da interface externa do RC (172.16.1.91). Guarda cada fluxo numa tabela de ligações para traduzir as respostas de volta para o endereço interno. Assim, a rede externa não precisa de conhecer as redes internas, e vários hosts partilham um único endereço.

### O que acontece quando o tux93 faz ping ao servidor FTP com NAT desativado? Porquê?

O ping falha com 100% de perdas: o registo exp4_NAT_off mostra 5 Echo Requests e nenhuma resposta. Os pedidos saem do RC com origem 172.16.90.1, e o servidor responde para o seu gateway, que não tem rota para 172.16.90.0/24. A resposta é descartada fora da bancada, e por isso também não chega nenhum erro ICMP ao tux93.

## Anexos: registos capturados

| Ficheiro | Interface | Conteúdo | Tramas |
| --- | --- | --- | --- |
| exp4_1.pcapng | tux93 if_e1 | Pings a 172.16.90.254, 172.16.91.253, 172.16.91.1, 172.16.91.254 e 172.16.1.91 | 48 |
| exp4_tux93_alcance.pcapng | tux93 if_e1 | Os mesmos destinos e ainda 8.8.8.8 e 1.1.1.1 (Destination Unreachable do RC) | 86 |
| exp4_viaRC_v2.pcap | tux92 if_e2 | Rota via RC, accept_redirects=0: 5 pings, 4 redirects, traceroute de 3 saltos | 38 |
| exp4_redirect_v2.pcap | tux92 if_e2 | Rota 172.16.0.0/16 via RC, accept_redirects=1: 1 redirect, traceroute de 2 saltos | 33 |
| exp4_NAT_on.pcapng | tux93 if_e1 | Ping a 172.16.1.10 com NAT: 5 pedidos, 5 respostas | 31 |
| exp4_NAT_off.pcapng | tux93 if_e1 | Ping a 172.16.1.10 sem NAT: 5 pedidos, 0 respostas | 33 |

As restantes tramas são tráfego de controlo dos equipamentos MikroTik: STP, MNDP (UDP 5678), CDP e LLDP. Os registos de tux92 foram obtidos com `sudo tcpdump -i if_e2 -Z root -w <ficheiro>` e copiados para o tux93 com scp.
