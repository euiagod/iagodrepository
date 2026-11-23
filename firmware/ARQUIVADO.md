# Dashboard Up TSI — ARQUIVADO

**Status:** arquivado em 2026-11-23. Não está em desenvolvimento.

## Por que parou
O projeto virou redundante: o uso real migrou para o **UDASH (ProTune)**, que é mais atual
e versátil e resolve o mesmo problema sem manter firmware próprio.

## O que ficou pronto (firmware v2)
- 17 PIDs OBD-II com ciclo escalonado, Mode 22 VW com fallback para MAP
- 6 telas por toque (MAIN, DETAIL, SENSORS, GEAR, LAUNCH, VCDS)
- Launch control, marcha calculada, camada UDS single-frame

## O que ficou pendente
- Frame CAN do TC toggle (`include/config.h`: `TC_CAN_ID`, `TC_PAYLOAD_*`)
- Validar no carro os PIDs Mode 22 (0x04A2/0x04A3/0x04C1)
- Confirmar endereços UDS (0x7A0, 0x760, 0x765) e routine IDs reais

## Conhecimento que vale reaproveitar
Ver `CLAUDE.md` na raiz: parâmetros do CAN do Up TSI (500 kbps, 0x7E0/0x7DF/0x7E8),
análise do firmware ProTune (.FRW cifrado com XOR, bloco = CAN ID) e procedimento de
captura de frames com candump.

## Se for retomar
Antes de escrever código, responda: o que o UDASH **não** faz que você precisa?
Só vale retomar se a resposta for uma função específica (ex.: assistente de voz,
telemetria de performance), não um painel completo.
