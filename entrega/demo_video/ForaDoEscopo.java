/**
 * Demonstração para o vídeo: usa duas instruções fora do escopo da JVM do grupo.
 * "throw" gera athrow e o cast gera checkcast.
 * Compilar: javac --release 8 ForaDoEscopo.java
 */
public class ForaDoEscopo {
    public static void main(String[] args) {
        System.out.println("antes do throw");
        throw new IllegalStateException("athrow nao faz parte do escopo");
    }
}
