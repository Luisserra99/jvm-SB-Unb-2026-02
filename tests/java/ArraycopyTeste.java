public class ArraycopyTeste {
    static class Pai {}
    static class Filho extends Pai {}
    public static void main(String[] args) {
        Object[] origem = {"ok", new Object(), "nao copia"};
        String[] destino = {"a", "b", "c"};
        try { System.arraycopy(origem, 0, destino, 0, 3); }
        catch (ArrayStoreException e) { System.out.println("tipo incompativel"); }
        for (int i = 0; i < destino.length; i++) System.out.println(destino[i]);
        Object[] nulos = {null, "sim"};
        System.arraycopy(nulos, 0, destino, 0, 2);
        System.out.println(destino[0] == null);
        System.out.println(destino[1]);
        Pai[] pais = new Pai[1];
        Filho filho = new Filho();
        System.arraycopy(new Filho[]{filho}, 0, pais, 0, 1);
        System.out.println(pais[0] == filho);
        Object[] misto = {new int[]{1}, new long[]{2}};
        int[][] matriz = new int[2][];
        try { System.arraycopy(misto, 0, matriz, 0, 2); }
        catch (ArrayStoreException e) { System.out.println("matriz incompativel"); }
        System.out.println(matriz[0][0]);
        System.out.println(matriz[1] == null);
        int[] v = {1, 2, 3, 4};
        System.arraycopy(v, 0, v, 1, 3);
        for (int i = 0; i < v.length; i++) System.out.println(v[i]);
        try { System.arraycopy(new int[1], 0, new long[1], 0, 0); }
        catch (ArrayStoreException e) { System.out.println("primitivos incompativeis"); }
        try { System.arraycopy(v, -1, v, 0, 1); }
        catch (IndexOutOfBoundsException e) { System.out.println("indice invalido"); }
        try { System.arraycopy(null, 0, v, 0, 1); }
        catch (NullPointerException e) { System.out.println("nulo"); }
    }
}
