import java.io.*;
import java.lang.reflect.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import java.util.concurrent.atomic.AtomicLong;

/** Authored finite operands and passive observations of unchanged source bodies. */
public final class FallingTickObservation {
    static volatile int active = -1;
    static fd world;
    static lm chunk;
    static ju actor;
    static Random shared;
    static Path archive;
    static int fault, network, nativeLinks, writes, execs;
    static final List<hl> items = new ArrayList<>();
    static final List<Object> events = new ArrayList<>();

    static void need(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
    static Field field(Class<?> type, String name) throws Exception {
        Field f = type.getDeclaredField(name);
        f.setAccessible(true);
        return f;
    }
    static Object get(Object owner, Class<?> type, String name) throws Exception {
        return field(type, name).get(owner);
    }
    static String d(double value) {
        return String.format(Locale.ROOT, "%016x", Double.doubleToRawLongBits(value));
    }
    static String f(float value) {
        return String.format(Locale.ROOT, "%08x", Float.floatToRawIntBits(value));
    }
    static Map<String, Object> map(Object... pairs) {
        return ConstructorJson.map(pairs);
    }
    static Object random(Random r) throws Exception {
        if (r == null) return null;
        return List.of(String.format(Locale.ROOT, "%016x", ((AtomicLong)get(r, Random.class, "seed")).get()),
                       get(r, Random.class, "haveNextNextGaussian"),
                       d((Double)get(r, Random.class, "nextNextGaussian")));
    }
    static Map<String, Object> primitive(Object owner, Class<?> type) throws Exception {
        Map<String, Object> result = new TreeMap<>();
        for (Field field : type.getDeclaredFields()) {
            if (Modifier.isStatic(field.getModifiers()) || !field.getType().isPrimitive() ||
                field.getName().equals("aD")) continue;
            field.setAccessible(true);
            Object value = field.get(owner);
            result.put(field.getName(), value instanceof Double ? d((Double)value)
                       : value instanceof Float ? f((Float)value) : value);
        }
        return result;
    }
    static Object entity(sn e) throws Exception {
        return map("base", primitive(e, sn.class), "bounds",
            List.of(d(e.aW.a), d(e.aW.b), d(e.aW.c), d(e.aW.d), d(e.aW.e), d(e.aW.f)),
            "world", e.aI == world ? "PRIMARY" : e.aI == null ? null : "FOREIGN");
    }
    static int membership(sn e) {
        int count = 0;
        for (List<?> slice : chunk.m) for (Object member : slice) if (member == e) ++count;
        return count;
    }
    static Object item(hl e) throws Exception {
        return map("entity", entity(e), "item", primitive(e, hl.class),
            "stack", List.of(e.a.c, e.a.a, get(e.a, iz.class, "d"), e.a.b),
            "world_member", world.b.contains(e), "chunk_members", membership(e));
    }
    static int index(int x, int y, int z) {
        return ((x & 15) << 11) | ((z & 15) << 7) | y;
    }
    static void cell(int x, int y, int z, int id) {
        chunk.b[index(x, y, z)] = (byte)id;
    }
    static String fnv(byte[] bytes) {
        long hash = 0xcbf29ce484222325L;
        for (byte b : bytes) hash = (hash ^ (b & 255)) * 0x100000001b3L;
        return String.format(Locale.ROOT, "%016x", hash);
    }
    static Object state() throws Exception {
        List<Object> cells = new ArrayList<>(), dropped = new ArrayList<>(), queue = new ArrayList<>();
        for (int x = 7; x <= 9; ++x) for (int z = 7; z <= 9; ++z) for (int y = 6; y <= 9; ++y) {
            int at = index(x, y, z);
            cells.add(List.of(x, y, z, chunk.b[at] & 255, (chunk.e.a[at >> 1] >> ((at & 1) * 4)) & 15));
        }
        for (hl e : items) dropped.add(item(e));
        for (Object entry : (Set<?>)get(world, fd.class, "E")) {
            qy q = (qy)entry;
            queue.add(List.of(q.a, q.b, q.c, q.d, q.e));
        }
        return map("actor", entity(actor), "falling", primitive(actor, ju.class),
            "actor_random", random(actor.bs), "world_random", random(world.r), "math_random", random(shared),
            "cells", cells, "planes", List.of(fnv(chunk.b), fnv(chunk.e.a), fnv(chunk.f.a), fnv(chunk.g.a), fnv(chunk.h)),
            "items", dropped, "world_entities", world.b.size(), "scheduled", queue,
            "membership", ((Set<?>)get(world, fd.class, "F")).size(), "remote", world.B,
            "editing", world.o, "events", new ArrayList<>(events));
    }
    static List<Object> tail() {
        return List.of(actor.b, actor.be, chunk.b[index(8, 8, 8)] & 255);
    }
    static final class Observer implements pm {
        public void a(int x, int y, int z) {
            List<Object> event = new ArrayList<>(List.of("cell", x, y, z));
            event.addAll(tail()); events.add(event);
            if (fault == 1 && x == 8 && y == 8 && z == 8)
                throw new IllegalStateException("authored Falling Sand cell observer failure");
        }
        public void b(int x, int y, int z, int a, int b, int c) {
            List<Object> event = new ArrayList<>(List.of("range", x, y, z, a, b, c));
            event.addAll(tail()); events.add(event);
        }
        public void a(sn e) {
            need(e instanceof hl, "actual Item publication");
            items.add((hl)e);
            List<Object> event = new ArrayList<>(List.of("add", items.size() - 1, world.b.contains(e), membership(e)));
            event.addAll(tail()); events.add(event);
            if (fault == 2) throw new IllegalStateException("authored Falling Sand Item observer failure");
        }
        public void a(String n, double x, double y, double z, float volume, float pitch) {
            events.add(List.of("sound", n, d(x), d(y), d(z), f(volume), f(pitch)));
        }
        public void a(String n, double x, double y, double z, double a, double b, double c) { throw new AssertionError("particle"); }
        public void b(sn e) { throw new AssertionError("remove"); }
        public void e() { throw new AssertionError("refresh"); }
        public void a(String n, int x, int y, int z) { throw new AssertionError("record"); }
        public void a(int x, int y, int z, ow e) { throw new AssertionError("tile"); }
        public void a(gs p, int effect, int x, int y, int z, int data) { throw new AssertionError("level"); }
    }
    static void setup(int[] p) throws Exception {
        world = new fd(new wy(), "FallingTick", xa.a(0), 23L);
        for (int x = 0; x <= 1; ++x) for (int z = 0; z <= 1; ++z) {
            lm c = world.c(x, z);
            need(c.getClass() == lm.class, "canonical source Chunk");
            Arrays.fill(c.b, (byte)0); Arrays.fill(c.e.a, (byte)0);
            Arrays.fill(c.f.a, (byte)255); Arrays.fill(c.g.a, (byte)0);
            Arrays.fill(c.h, (byte)0); c.i = 0;
        }
        chunk = world.c(0, 0);
        if (p[3] == 1) cell(8, 8, 8, p[1]);
        if (p[3] == 2) cell(8, 8, 8, 13);
        if (p[3] >= 3) for (int x = 0; x < 16; ++x) for (int z = 0; z < 16; ++z) cell(x, 7, z, 1);
        if (p[3] == 4) cell(8, 8, 8, 50);
        chunk.i = 128;
        for (int x = 0; x < 16; ++x) for (int z = 0; z < 16; ++z) {
            int height = 0;
            for (int y = 127; y >= 0; --y) if (chunk.b[index(x, y, z)] != 0 && chunk.b[index(x, y, z)] != 50) { height = y + 1; break; }
            chunk.h[(z << 4) | x] = (byte)height; chunk.i = Math.min(chunk.i, height);
            for (int y = 0; y < height; ++y) {
                int at = index(x, y, z); chunk.f.a[at >> 1] &= (byte)~(15 << ((at & 1) * 4));
            }
        }
        actor = new ju(world, 8.5, 8.5, 8.5, p[1]); actor.b = p[2];
        actor.aP = p[4] == 0 ? .25 : 0; actor.aQ = p[4] == 1 ? -.25 : 0;
        actor.aR = p[4] == 0 ? -.125 : 0; actor.bq = p[5] != 0; actor.aX = p[6] != 0;
        world.B = p[7] != 0; fault = p[8]; if (fault == 3) actor.aI = null;
        ((Set<?>)get(world, fd.class, "E")).clear(); ((Set<?>)get(world, fd.class, "F")).clear();
        ((List<?>)get(world, fd.class, "C")).clear();
        actor.bs.setSeed(38); world.r.setSeed(2468); shared.setSeed(0);
        items.clear(); events.clear(); world.a(new Observer());
    }
    @SuppressWarnings("removal")
    static final class Guard extends SecurityManager {
        public void checkPermission(Permission permission) {}
        public void checkConnect(String host, int port) { ++network; throw new SecurityException("network"); }
        public void checkListen(int port) { ++network; throw new SecurityException("listen"); }
        public void checkLink(String name) { ++nativeLinks; throw new SecurityException("native"); }
        public void checkWrite(String path) { ++writes; throw new SecurityException("write"); }
        public void checkDelete(String path) { ++writes; throw new SecurityException("delete"); }
        public void checkExec(String path) { ++execs; throw new SecurityException("exec"); }
    }
    @SuppressWarnings("removal")
    public static void main(String[] args) throws Exception {
        need(args.length == 4, "archive work profiles classes");
        archive = Path.of(args[0]).toRealPath(); System.setSecurityManager(new Guard());
        for (String name : Files.readAllLines(Path.of(args[3]), StandardCharsets.US_ASCII)) {
            Class<?> type = Class.forName(name, false, FallingTickObservation.class.getClassLoader());
            need(Path.of(type.getProtectionDomain().getCodeSource().getLocation().toURI()).toRealPath().equals(archive), "unchanged class origin");
            byte[] bytes; try (InputStream stream = type.getResourceAsStream("/" + name + ".class")) { need(stream != null, "class bytes"); bytes = stream.readAllBytes(); }
            System.out.println("CLASS " + name + " " + bytes.length + " " + HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(bytes)));
        }
        shared = (Random)get(null, Class.forName("java.lang.Math$RandomNumberGeneratorHolder"), "randomNumberGenerator");
        int profiles = 0, calls = 0;
        for (String line : Files.readAllLines(Path.of(args[2]), StandardCharsets.US_ASCII)) {
            int[] p = Arrays.stream(line.split(" ")).mapToInt(Integer::parseInt).toArray();
            need(p.length == 10 && p[0] == profiles, "ordered finite profile"); setup(p);
            for (int step = 0; step < p[9]; ++step) {
                Object before = state(); boolean returned = false; String exception = "NONE";
                List<String> frames = new ArrayList<>(); active = calls;
                try { actor.w_(); returned = true; }
                catch (Throwable failure) {
                    exception = failure.getClass().getName().replace('.', '/');
                    for (StackTraceElement frame : failure.getStackTrace()) {
                        if (frame.getClassName().equals("FallingTickObservation") && frame.getMethodName().equals("main")) break;
                        frames.add(frame.getClassName() + "." + frame.getMethodName());
                    }
                } finally { active = -1; }
                List<Object> entropy = new ArrayList<>(); for (hl e : items) entropy.add(random(e.bs));
                System.out.println("FALLING_TICK_ORIGINAL " + ConstructorJson.json(map("case", profiles, "step", step,
                    "returned", returned, "exception", exception, "exception_frames", frames,
                    "before", before, "after", state(), "item_random_unpaired", entropy)));
                ++calls;
            }
            ++profiles; world = null; actor = null; chunk = null; if (profiles % 4 == 0) System.gc();
        }
        need(network == 0 && nativeLinks == 0 && writes == 0 && execs == 0, "effect guards");
        System.out.println("FALLING_TICK_COMPLETE profiles=" + profiles + " calls=" + calls + " network=0 native=0 writes=0 exec=0 GUI=0");
    }
}
