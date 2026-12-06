public class InicializacaoMainTeste {
    static int valor = falhar();
    static int falhar() { throw new RuntimeException("falha antes do main"); }
    public static void main(String[] args) {
        try { System.out.println("main nao deve iniciar"); }
        catch (Throwable e) { System.out.println("main nao deve capturar"); }
    }
}
