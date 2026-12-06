/** Testa propagação, relançamento, identidade e throw null. */
public class AthrowTeste {
    static void thrower(RuntimeException original) {
        try {
            throw original;
        } catch (Throwable capturada) {
            throw capturada;
        }
    }

    public static void main(String[] args) {
        RuntimeException original = new RuntimeException();
        try {
            thrower(original);
            throw new AssertionError("excecao nao lancada");
        } catch (RuntimeException recebida) {
            if (recebida != original) {
                throw new AssertionError("objeto diferente");
            }
        }
        try {
            throw null;
        } catch (NullPointerException esperado) {
            return;
        }
    }
}
