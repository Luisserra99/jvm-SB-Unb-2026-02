# Programas extras de teste do interpretador

Os exemplos do professor (`exemplos_leitor_bytecode/`) não exercitam exceções, herança com
classes abstratas, interfaces, `<clinit>`, strings, aritmética de borda, `wide`, `goto_w` nem
`ldc_w`. Estes programas cobrem essas lacunas.

| Programa | O que testa |
|---|---|
| `Excecoes.java` | ArithmeticException (int e long), ArrayIndexOutOfBounds, NullPointer, NegativeArraySize, propagação entre frames, `finally`, exceção não tratada (código 1) |
| `AthrowTeste.java` | lançamento explícito, relançamento entre frames, preservação de identidade e `throw null` |
| `InicializacaoEstaticaTeste.java` | Falha de `<clinit>` em getstatic, invokestatic e new; superclasse; uso posterior; Error preservado; método estático herdado; inicialização bem-sucedida |
| `InicializacaoMainTeste.java` | Falha antes de main: não executa main, código 1 |
| `ArraycopyTeste.java` | Compatibilidade de referências, cópia parcial, nulos, herança, arrays multidimensionais, sobreposição, primitivos incompatíveis e limites |
| `Heranca.java` | classe abstrata, `super(...)`, `super.toString()`, reescrita, polimorfismo por interface, `<clinit>`, campos estáticos e de instância herdados |
| `Textos.java` | String, StringBuilder, concatenação, internação de literais, `switch` em String, `char[]`, UTF-8, Integer/Math, stderr |
| `Numeros.java` | overflow, `INT_MIN / -1`, shifts, conversões com saturação, NaN, formatação de float/double, arrays `long[][]` e `boolean[]` |
| `Grande.java` (gerado) | 300 locais (`wide`), método com mais de 32 KiB (`goto_w`), `ldc_w`, StackOverflowError capturado |

- `classes/`: compilados com `javac --release 8` (JDK 21), versionados para que os testes
  rodem sem JDK.
- Exceção: `AthrowTeste.class` foi montado como bytecode Java 5 (major 49), sem compilador,
  e testa os mesmos comportamentos descritos pelo fonte; foi verificado na JVM Java 8.
  Ao recompilar os fontes com `javac`, o código gerado pode diferir, mas deve passar no teste.
- `esperado/<Classe>.stdout` e `.codigo`: saída e código de saída da JVM real (OpenJDK 25).
- Para recompilar: `javac --release 8 -d tests/java/classes tests/java/*.java`.

Os testes rodam com `make teste-interpretador` (ver `tests/rodar_interpretador.sh`).
