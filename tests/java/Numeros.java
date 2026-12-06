public class Numeros {
    static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
    public static void main(String[] args) {
        int max = Integer.MAX_VALUE;
        System.out.println(max + 1);
        System.out.println(Integer.MIN_VALUE / -1);
        System.out.println(-7 / 2 + " " + -7 % 2 + " " + (-7 >> 1) + " " + (-7 >>> 28) + " " + (1 << 33));
        long l = Long.MAX_VALUE;
        System.out.println(l + 1);
        System.out.println((-9L >> 1) + " " + (-9L >>> 60) + " " + (5L << 65) + " " + (l ^ 0xFFL));
        float f = 1.0f / 3;
        double d = 1.0 / 3;
        System.out.println(f + " " + d + " " + (float) d + " " + (f * 3));
        System.out.println(0.1 + 0.2);
        System.out.println(1.0 / 0 + " " + -1.0 / 0 + " " + 0.0 / 0 + " " + (0.0 == -0.0));
        System.out.println((int) 3.99e10 + " " + (long) -1e30 + " " + (int) Double.NaN + " " + (int) -2.7f);
        System.out.println((byte) 200 + " " + (short) 70000 + " " + (char) 65 + " " + (int) 'z');
        System.out.println(1e7 + " " + 1e-3 + " " + 1e-4 + " " + 123456789.0f + " " + 100.0);
        System.out.println(7.5 % 2 + " " + -7.5f % 2);
        double nan = Double.NaN;
        System.out.println((nan < 1) + " " + (nan > 1) + " " + (nan != nan));
        System.out.println(fib(20));
        int soma = 0;
        for (int i = 0; i < 1000; i++) soma += i * i;
        System.out.println(soma);
        long[][] m = new long[3][4];
        m[2][3] = 9;
        System.out.println(m.length + " " + m[0].length + " " + m[2][3]);
        boolean[] bs = new boolean[2];
        bs[1] = true;
        System.out.println(bs[0] + " " + bs[1]);
        int a = 5;
        a += 300; a -= 1000; a++;
        System.out.println(a);
    }
}
