import java.lang.reflect.*;
import java.nio.file.Path;
import java.security.Permission;
import java.util.*;
import java.util.concurrent.atomic.AtomicLong;

/** Unchanged n auxiliary1003 and fd sound bodies on prepared original receivers. */
public final class DoorSoundObservation {
    static int network, nativeLinks, sounds;
    static String sound;
    static long sx, sy, sz;
    static int volume, pitch;
    static final long[][] CASES = {
        {0, 42, 3, 64, 5, 0, 0}, {4096, 43, 3, 64, 5, 4, 0},
        {4096, -1, 2147483647, -2147483648L, -16777217, -2147483648L, 0},
        {0, Long.MAX_VALUE, -2147483648L, 2147483647, 16777217, 2147483647, 0},
        {0, 42, 3, 64, 5, 0, 1}, {4096, 42, 3, 64, 5, 0, 1},
        {4096, 42, 3, 64, 5, 0, 2}, {4096, 42, 3, 64, 5, 0, 3},
        {0, 42, 3, 64, 5, 0, 3}, {0, 42, 3, 64, 5, 4, 0}
    };
    static void require(boolean b, String m) { if (!b) throw new AssertionError(m); }
    static Field field(Class<?> c, String n) throws Exception {
        Field f = c.getDeclaredField(n); f.setAccessible(true); return f;
    }
    static Object raw(Class<?> c) throws Exception {
        Class<?> rf = Class.forName("sun.reflect.ReflectionFactory");
        Object f = rf.getMethod("getReflectionFactory").invoke(null);
        Constructor<?> ctor = (Constructor<?>)rf.getMethod("newConstructorForSerialization", Class.class,
                Constructor.class).invoke(f, c, Object.class.getDeclaredConstructor());
        return ctor.newInstance();
    }
    static long state(Random r) throws Exception { return ((AtomicLong)field(Random.class,"seed").get(r)).get(); }
    @SuppressWarnings("removal")
    public static void main(String[] args) throws Exception {
        Path jar = Path.of(args[0]).toRealPath();
        System.setSecurityManager(new SecurityManager() {
            public void checkPermission(Permission p) {}
            public void checkConnect(String h, int p) { ++network; throw new SecurityException("network denied"); }
            public void checkListen(int p) { ++network; throw new SecurityException("listener denied"); }
            public void checkWrite(String p) { throw new SecurityException("write denied"); }
            public void checkLink(String p) { ++nativeLinks; throw new SecurityException("native denied"); }
        });
        for (Class<?> c : new Class<?>[]{n.class, fd.class, pm.class})
            require(Path.of(c.getProtectionDomain().getCodeSource().getLocation().toURI()).toRealPath().equals(jar),
                    "foreign original class");
        Random math = (Random)field(Class.forName("java.lang.Math$RandomNumberGeneratorHolder"),
                "randomNumberGenerator").get(null);
        for (int mode = 0; mode < CASES.length; ++mode) {
            long[] c = CASES[mode];
            n renderer = (n)raw(n.class);
            fd world = (fd)raw(fd.class);
            Random random = new Random(c[1]);
            math.setSeed(c[0]);
            field(fd.class,"r").set(world, c[6] == 1 ? null : random);
            pm listener = (pm)Proxy.newProxyInstance(pm.class.getClassLoader(), new Class<?>[]{pm.class},
                    (proxy, method, values) -> {
                        require(method.getName().equals("a") && values.length == 6 && values[0] instanceof String,
                                "unexpected WorldAccess slot");
                        ++sounds; sound = (String)values[0];
                        sx = Double.doubleToRawLongBits((double)values[1]);
                        sy = Double.doubleToRawLongBits((double)values[2]);
                        sz = Double.doubleToRawLongBits((double)values[3]);
                        volume = Float.floatToRawIntBits((float)values[4]);
                        pitch = Float.floatToRawIntBits((float)values[5]);
                        return null;
                    });
            field(fd.class,"u").set(world, c[6] == 3 ? null : new ArrayList<>(List.of(listener)));
            field(n.class,"k").set(renderer, c[6] == 2 ? null : world);
            sounds = 0; sound = "-"; sx = sy = sz = 0; volume = pitch = 0;
            boolean failed = false;
            try { renderer.a((gs)null, 1003, (int)c[2], (int)c[3], (int)c[4], (int)c[5]); }
            catch (NullPointerException e) {
                failed = true;
                require(e.getStackTrace()[0].getClassName().equals(c[6] == 3 ? "fd" : "n"), "foreign failure");
            }
            System.out.printf("DOOR_SOUND %d %d %d %s %016x %016x %016x %08x %08x %d %d%n",
                    mode, failed ? 1 : 0, sounds, sound, sx, sy, sz, volume, pitch, state(math), state(random));
        }
        require(network == 0 && nativeLinks == 0, "external attempt");
        System.out.println("Original door sound: 10 rows; network=0; native=0; prepared-N-World=1");
    }
}
