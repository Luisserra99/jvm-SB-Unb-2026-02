public class Excecoes {
    static int dividir(int a, int b) { return a / b; }
    static int profundo(int n) { if (n == 0) return dividir(1, 0); return profundo(n - 1) + 1; }
    public static void main(String[] args) {
        try { System.out.println(dividir(10, 0)); }
        catch (ArithmeticException e) { System.out.println("capturou: " + e.getMessage()); }
        int[] v = new int[3];
        try { v[5] = 1; }
        catch (ArrayIndexOutOfBoundsException e) { System.out.println("indice: " + e.getMessage()); }
        try { System.out.println(profundo(5)); }
        catch (RuntimeException e) { System.out.println("propagou: " + e); }
        int[] nulo = null;
        try { System.out.println(nulo.length); }
        catch (NullPointerException e) { System.out.println("npe"); }
        finally { System.out.println("finally"); }
        try { int[] neg = new int[-2]; System.out.println(neg.length); }
        catch (NegativeArraySizeException e) { System.out.println("negativo: " + e.getMessage()); }
        long x = 7L;
        try { System.out.println(x % 0L); }
        catch (Exception e) { System.out.println("long: " + e.getMessage()); }
        System.out.println(dividir(9, 0));
    }
}
