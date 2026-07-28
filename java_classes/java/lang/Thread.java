package java.lang;

public class Thread implements Runnable {

    public static final int MIN_PRIORITY = 0;
    public static final int NORM_PRIORITY = 1;
    public static final int MAX_PRIORITY = 2;

    public Thread(Runnable target) {
        this.target = target;
    }

    //public static int activeCount()
    //public static Thread currentThread()
    //public String getName()
    //public int getPriority()
    //public void iterrupt()
    //public boolean isAlive()
    //public void join()

    public void run() {
        if (target != null) {
            target.run();
        }
    }

    //public void setPriority(int newPriority)

    public static native void sleep(long millis) throws InterruptedException;

    public native void start();

    //public String toString()
    //public static void yield()

    private Runnable target;

}
