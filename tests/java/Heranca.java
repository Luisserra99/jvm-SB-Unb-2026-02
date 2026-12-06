abstract class Forma {
    protected String nome;
    static int criadas;
    static { criadas = 100; }
    Forma(String nome) { this.nome = nome; criadas++; }
    abstract double area();
    public String toString() { return nome + " com area " + area(); }
}
class Retangulo extends Forma {
    double l, a;
    Retangulo(double l, double a) { super("retangulo"); this.l = l; this.a = a; }
    double area() { return l * a; }
}
class Quadrado extends Retangulo {
    Quadrado(double l) { super(l, l); nome = "quadrado"; }
    public String toString() { return "Q:" + super.toString(); }
}
interface Animal { String som(); }
class Cao implements Animal { public String som() { return "au"; } }
class Gato implements Animal { public String som() { return "miau"; } }
public class Heranca {
    static final int K = 3;
    static long contador;
    public static void main(String[] args) {
        Forma[] fs = { new Retangulo(2, 3), new Quadrado(4), new Retangulo(1.5, 2) };
        for (int i = 0; i < fs.length; i++) System.out.println(fs[i]);
        System.out.println(Forma.criadas);
        Animal[] as = { new Cao(), new Gato() };
        for (Animal a : as) System.out.println(a.som());
        Object o = new Cao();
        System.out.println(o.equals(o));
        System.out.println(o == as[0]);
        contador += K;
        contador *= 1000000000L;
        System.out.println(contador);
    }
}
