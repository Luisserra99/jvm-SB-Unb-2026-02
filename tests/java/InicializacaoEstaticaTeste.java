public class InicializacaoEstaticaTeste {
    static class Falha {
        static int valor = falhar();
        static int falhar() { throw new RuntimeException("falha"); }
    }
    static class Filha extends Falha {
        static int outro = 9;
    }
    static class ErroDireto {
        static int valor = falhar();
        static int falhar() { throw new Error("erro"); }
    }
    static class Boa {
        static int valor = calcular();
        static int calcular() { return 42; }
    }
    static class FalhaMetodo {
        static int valor = 1 / zero();
        static int zero() { return 0; }
        static void executar() { System.out.println("nao executa"); }
    }
    static class FalhaNew {
        static int valor = 1 / zero();
        static int zero() { return 0; }
    }
    static class Pai {
        static int metodo() { return 7; }
    }
    static class Herdeira extends Pai {
        static int valor = 1 / zero();
        static int zero() { return 0; }
    }
    public static void main(String[] args) {
        try { System.out.println(Filha.outro); }
        catch (ExceptionInInitializerError e) { System.out.println("primeira falha"); }
        catch (Throwable e) { System.out.println("tipo incorreto"); }
        try { System.out.println(Filha.outro); }
        catch (NoClassDefFoundError e) { System.out.println("filha invalida"); }
        try { System.out.println(Falha.valor); }
        catch (NoClassDefFoundError e) { System.out.println("super invalida"); }
        try { System.out.println(ErroDireto.valor); }
        catch (ExceptionInInitializerError e) { System.out.println("erro embrulhado incorretamente"); }
        catch (Error e) { System.out.println("erro preservado"); }
        System.out.println(Boa.valor);
        System.out.println(Boa.valor);
        System.out.println(Herdeira.metodo()); // inicia Pai, não Herdeira
        try { FalhaMetodo.executar(); }
        catch (ExceptionInInitializerError e) { System.out.println("falha invokestatic"); }
        try { FalhaMetodo.executar(); }
        catch (NoClassDefFoundError e) { System.out.println("metodo invalido"); }
        try { new FalhaNew(); }
        catch (ExceptionInInitializerError e) { System.out.println("falha new"); }
        try { new FalhaNew(); }
        catch (NoClassDefFoundError e) { System.out.println("new invalido"); }
    }
}
