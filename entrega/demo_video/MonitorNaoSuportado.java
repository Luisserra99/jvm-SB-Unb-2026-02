/** Demonstra a limitação de sincronização: monitorenter (0xC2). */
public class MonitorNaoSuportado {
    public static void main(String[] args) {
        Object trava = new Object();
        synchronized (trava) {
            System.out.println("dentro do monitor");
        }
    }
}
