package javax.microedition.midlet;

public abstract class MIDlet {
    protected MIDlet() {}

    protected abstract void destroyApp(boolean unconditional) throws MIDletStateChangeException;

    public final String getAppProperty(String key) {
        return System.getProperty(key);
    }

    protected abstract void pauseApp();
    
    protected abstract void startApp() throws MIDletStateChangeException;

}
