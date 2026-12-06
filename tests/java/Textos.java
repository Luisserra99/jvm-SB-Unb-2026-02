public class Textos {
    public static void main(String[] args) {
        String s = "Ola, mundo";
        System.out.println(s.length() + " " + s.charAt(4) + " " + s.toUpperCase() + " " + s.substring(5).trim());
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < 5; i++) sb.append(i).append(',');
        sb.append(true).append(2.5f).append('x').append(10L).append(1e10).append((Object) null);
        System.out.println(sb.toString());
        System.out.println(sb.reverse());
        String a = "abc", b = "ab" + "c";
        System.out.println(a == b);
        System.out.println("abc".equals(new String("abc")) + " " + "abc".compareTo("abd") + " " + "x".hashCode());
        System.out.println(s.indexOf("mundo") + " " + s.indexOf('z') + " " + s.contains("la") + " " + s.startsWith("Ola"));
        char[] cs = { 'j', 'v', 'm' };
        System.out.println(cs);
        System.out.println(String.valueOf(cs) + String.valueOf(3.0) + String.valueOf(-7));
        System.out.println(Integer.parseInt("-123") + 1);
        System.out.println(Math.max(3, 9) + " " + Math.abs(-2.5) + " " + Math.sqrt(16.0) + " " + Math.pow(2, 10));
        System.out.println("acentuação: ção ü €");
        switch (args.length == 0 ? "dois" : "um") {
            case "um": System.out.println(1); break;
            case "dois": System.out.println(2); break;
            default: System.out.println(0);
        }
        System.out.print("sem quebra");
        System.out.println();
        System.err.println("para o stderr");
    }
}
