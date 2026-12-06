# Exemplo anterior do vídeo

`ForaDoEscopo.class` e seu fonte foram preparados quando `athrow` ainda não era implementado.
Eles foram preservados como referência histórica: o exemplo agora lança uma exceção Java, em vez
de demonstrar um opcode ausente. Use a lista atual de limitações no README para a entrega.

## Demonstração atual

`MonitorNaoSuportado.class` (Java 8) demonstra `monitorenter` ausente. Na raiz:

```powershell
.\bin\jvm.exe -i entrega\demo_video\MonitorNaoSuportado.class
```

A saída de erro informa `opcode 0xC2 (monitorenter) nao implementado` e o código de saída é 1.
