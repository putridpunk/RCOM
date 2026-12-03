# Lab 2 – Experiência 2: Implementar duas bridges num switch

Bancada 9 (Y = 9) · 3 de dezembro de 2026

## Arquitetura da rede

O switch MikroTik (CRS326-24G-2S+, RouterOS 6.43.16) é dividido em duas bridges, que funcionam como dois switches lógicos independentes: a **bridge90** liga o tux93 e o tux94 (sub-rede 172.16.90.0/24) e a **bridge91** liga o tux92 (sub-rede 172.16.91.0/24). Não existe nenhum router entre as duas sub-redes nesta experiência, pelo que o tux92 fica isolado do tux93 e do tux94.

```
        tux93                  tux94                       tux92
   172.16.90.1/24        172.16.90.254/24             172.16.91.1/24
        |                      |                            |
     if_e2                  if_e2                        if_e2
        |                      |                            |
+-------+----------------------+----------------------------+--------+
|    ether5                 ether4                       ether3      |
|  +--------------------------------------+   +-------------------+  |
|  |  bridge90 · 172.16.90.0/24           |   | bridge91 ·        |  |
|  |  domínio de broadcast 1              |   | 172.16.91.0/24    |  |
|  +--------------------------------------+   | domínio 2         |  |
|                                             +-------------------+  |
|                        Switch MikroTik                             |
+--------------------------------------------------------------------+
```

| Máquina | Interface | Endereço IP | Endereço MAC | Porta do switch | Bridge |
| --- | --- | --- | --- | --- | --- |
| tux93 | if_e2 | 172.16.90.1/24 | ec:75:0c:c2:3c:7f | ether5 | bridge90 |
| tux94 | if_e2 | 172.16.90.254/24 | ec:75:0c:c2:31:93 | ether4 | bridge90 |
| tux92 | if_e2 | 172.16.91.1/24 | ec:75:0c:c2:32:14 | ether3 | bridge91 |

Todas as máquinas mantêm também a interface de gestão `if_mng` (10.227.20.9X/24), com a rota predefinida para 10.227.20.254.

## Objetivos

- Configurar uma terceira máquina (tux92) numa sub-rede IP diferente.
- Criar duas bridges no switch MikroTik e distribuir as portas por elas, formando duas LANs virtuais no mesmo equipamento físico.
- Verificar, com ping e com o Wireshark/tcpdump, que cada bridge é um domínio de broadcast separado e que não há comunicação entre as duas sub-redes sem um router.

## Principais comandos de configuração

### Interfaces dos tux

```bash
# tux93
sudo ifconfig if_e1 0.0.0.0
sudo ifconfig if_e2 up
sudo ifconfig if_e2 172.16.90.1/24

# tux94
sudo ifconfig if_e1 0.0.0.0
sudo ifconfig if_e2 172.16.90.254/24

# tux92
sudo ifconfig enp2s0 down
sudo ifconfig if_e2 172.16.91.1/24

# verificação (em cada tux)
ifconfig if_e2
route -n
```

### Switch MikroTik

Consola série no GTKterm (`/dev/ttyS0`, 115200 bps 8-N-1, utilizador `admin`, sem palavra-passe):

```text
/system reset-configuration
/interface bridge add name=bridge90
/interface bridge add name=bridge91

/interface bridge port remove [find interface=ether3]
/interface bridge port remove [find interface=ether4]
/interface bridge port remove [find interface=ether5]

/interface bridge port add bridge=bridge91 interface=ether3
/interface bridge port add bridge=bridge90 interface=ether4
/interface bridge port add bridge=bridge90 interface=ether5
/interface bridge port print brief
```

No estado final, `/interface bridge port print brief` mostra ether3 na bridge91 e ether4 e ether5 na bridge90; as restantes portas ficam na bridge predefinida.

### Testes

```bash
# nos três tux: responder a pings em broadcast (por omissão o Linux ignora-os)
sudo sysctl net.ipv4.icmp_echo_ignore_broadcasts=0

# Passos 4-6 (captura no tux93)
sudo tcpdump -i if_e2 -w exp2_1_tux93.pcap &
ping -c 5 172.16.90.254        # tux93 -> tux94
ping -c 5 172.16.91.1          # tux93 -> tux92
sudo pkill tcpdump

# Passos 7-9 (capturas nos três tux; ping no tux93)
ping -b 172.16.90.255

# Passo 10 (capturas nos três tux; ping no tux92)
ping -b 172.16.91.255
```

## Registos relevantes e análise

Os registos confirmam que os pacotes de broadcast de uma bridge nunca chegam à outra. A tabela resume o tráfego ICMP e ARP de cada captura; o restante tráfego é STP, LLDP, CDP e MNDP gerado pelo switch, e mDNS.

| Teste | Ficheiro | Pacotes | ICMP e ARP observados | Resultado do ping |
| --- | --- | --- | --- | --- |
| tux93 → tux94 e tux93 → tux92 (unicast) | `exp2_1_tux93.pcap` | 25 | 4 echo request e 4 echo reply entre ec:75:0c:c2:3c:7f e ec:75:0c:c2:31:93; 2 pares ARP request/reply unicast; nenhum pacote para 172.16.91.1 | tux94: 5/5 respostas; tux92: 100% perdas |
| `ping -b 172.16.90.255` no tux93 | `exp2_2_tux93.pcap` | 239 | 11 echo request para ff:ff:ff:ff:ff:ff; 11 echo reply unicast de 172.16.90.254 | 11 respostas do tux94 + 11 duplicados do próprio tux93 |
| `ping -b 172.16.90.255` no tux93 | `exp2_2_tux94.pcap` | 60 | Os mesmos 11 echo request recebidos e 11 echo reply enviados | — |
| `ping -b 172.16.90.255` no tux93 | `exp2_2_tux92.pcapng` | 1 | Nenhum (apenas 1 BPDU STP) | — |
| `ping -b 172.16.91.255` no tux92 | `exp2_3_tux92.pcapng` | 159 | 23 echo request de ec:75:0c:c2:32:14 para ff:ff:ff:ff:ff:ff; 0 echo reply | Apenas respostas do próprio tux92 |
| `ping -b 172.16.91.255` no tux92 | `exp2_3_tux93.pcap` | 22 | Nenhum | — |
| `ping -b 172.16.91.255` no tux92 | `exp2_3_tux94.pcap` | 21 | Nenhum | — |

Observações:

- **Ping unicast para o tux92.** O tux93 não tem rota para 172.16.91.0/24, pelo que os pacotes seguem a rota predefinida pela `if_mng` e nunca saem pela interface ligada ao switch. Por isso não aparecem na captura da `if_e2`.
- **ARP unicast.** Os pedidos ARP entre o tux93 e o tux94 foram enviados em unicast porque as entradas já existiam em cache; o kernel apenas confirmou o endereço MAC.
- **Duplicados no ping em broadcast.** Os "duplicados" são as respostas do próprio emissor, tratadas localmente pelo kernel e por isso ausentes das capturas.
- **Pacotes de descoberta do switch.** Os pacotes MNDP, LLDP e CDP identificam a bridge de origem: indicam bridge90 nas capturas do tux93 e do tux94 e bridge91 na do tux92, o que confirma a configuração ao nível 2.
- **Sobreposição temporal.** Durante o ping em broadcast do tux92 (09:34:12–09:34:35), as capturas do tux93 (até 09:34:26) e do tux94 (até 09:34:30) estavam ativas e não registaram nenhum pacote ICMP. A captura `exp2_2_tux93.pcap`, ativa até 09:37:12, também não contém pacotes de 172.16.91.1.

## Respostas às questões

**Como configurar a bridge90?**

Na consola do switch cria-se a bridge com `/interface bridge add name=bridge90`. Depois retiram-se da bridge predefinida as portas do tux93 e do tux94 (`/interface bridge port remove [find interface=etherX]`) e adicionam-se à nova bridge (`/interface bridge port add bridge=bridge90 interface=etherX`). Uma porta só pode pertencer a uma bridge de cada vez, por isso a remoção é obrigatória. O resultado verifica-se com `/interface bridge port print brief`. A bridge91 configura-se da mesma forma com a porta do tux92.

**Quantos domínios de broadcast existem? Como se conclui isso a partir dos registos?**

Existem dois domínios de broadcast, um por bridge: {tux93, tux94} na bridge90 e {tux92} na bridge91. Uma bridge só reencaminha tramas entre as suas próprias portas, incluindo as de destino ff:ff:ff:ff:ff:ff.

Os registos mostram-no diretamente:

- O `ping -b 172.16.90.255` no tux93 aparece nas capturas do tux93 e do tux94 (11 pedidos e 11 respostas em cada), e o tux94 responde. Na captura do tux92 não aparece nenhum destes pacotes.
- O `ping -b 172.16.91.255` no tux92 aparece apenas na captura do tux92 (23 pedidos, 0 respostas). Nas capturas do tux93 e do tux94 não há nenhum pacote ICMP.

Além disso, o ping unicast do tux93 para o tux92 falha. Para as duas sub-redes comunicarem é preciso um router entre elas, que é o que se configura na Experiência 3 (tux94 como router).
