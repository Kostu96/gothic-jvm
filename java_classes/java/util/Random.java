package java.util;

public class Random {

    public Random(long seed) { setSeed(seed); }

    public synchronized void setSeed(long seed) {
       this.seed = (seed ^ 0x5DEECE66DL) & ((1L << 48) - 1);
    }

    private long seed;
}
