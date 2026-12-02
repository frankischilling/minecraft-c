import java.io.*;
import java.lang.reflect.*;
import java.nio.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.Permission;
import java.util.*;
import java.util.concurrent.atomic.AtomicLong;
import net.minecraft.client.Minecraft;
import org.lwjgl.BufferUtils;
import org.lwjgl.opengl.*;

/** Genuine constructors, authored finite operands and passive state observations. */
public final class FallingObservation {
    static volatile int active = -1;
    static kq app;
    static fd world;
    static dc camera;
    static th manager;
    static gn renderer;
    static cv observedCv;
    static ju actor;
    static sn wrongActor;
    static uu block;
    static nw tess;
    static ji engine;
    static Path directory, natives, archive;
    static int network, deniedWrites, execs, worldEvents, activeNetwork, activeExecs;
    static final List<Object> setupDenials = new ArrayList<>();
    static final List<String> links = new ArrayList<>();
    static final String[] LIGHT = {"n", "o", "p", "q", "r", "s", "t", "u", "v",
                                   "w", "x", "y", "z", "A", "B", "C", "D", "E",
                                   "F", "G", "H", "I", "J", "K", "L", "M", "N"};
    static final String[] COLORS = {"P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "aa"};
    static final String[] FLAGS = {"ab", "ac", "ad", "ae", "af", "ag",
                                   "ah", "ai", "aj", "ak", "al", "am"};
    static final float[][] BOX = {{0, 0, 0, 1, 1, 1},
                                  {.125f, .25f, .375f, .875f, .75f, .625f},
                                  {-.25f, -.5f, -.125f, 1.5f, 1.25f, 1.75f}};
    static final double[][] POSITION = {
        {8.75, 64.25, 8.5}, {-.25, 64.75, -.75}, {16.125, 65.125, -.125}};
    static final double[][] RENDER = {
        {.125, -.5, 1.75}, {16777217.25, -16777217.75, -0.0}, {-3.125, 2.25, -4.5}};

    static void need(boolean v, String m) {
        if (!v)
            throw new AssertionError(m);
    }

    static Field field(Class<?> c, String n) throws Exception {
        Field f = c.getDeclaredField(n);
        f.setAccessible(true);
        return f;
    }

    static Object get(Object o, Class<?> c, String n) throws Exception {
        return field(c, n).get(o);
    }

    static String f(float v) {
        return String.format(Locale.ROOT, "%08x", Float.floatToRawIntBits(v));
    }

    static String d(double v) {
        return String.format(Locale.ROOT, "%016x", Double.doubleToRawLongBits(v));
    }

    static Object value(Object v) {
        return v instanceof Float ? f((Float)v) : v instanceof Double ? d((Double)v) : v;
    }

    static Map<String, Object> primitive(Object o, Class<?> c) throws Exception {
        Map<String, Object> r = new TreeMap<>();
        for (Field f : c.getDeclaredFields())
            if (!Modifier.isStatic(f.getModifiers()) && f.getType().isPrimitive()) {
                f.setAccessible(true);
                r.put(f.getName(), value(f.get(o)));
            }
        return r;
    }

    static List<Object> bounds() {
        return List.of(d(block.bs), d(block.bt), d(block.bu), d(block.bv), d(block.bw),
                       d(block.bx));
    }

    static List<String> words(int n) throws Exception {
        int[] raw = (int[])get(tess, nw.class, "g");
        List<String> r = new ArrayList<>();
        for (int i = 0; i < Math.min(n, raw.length); ++i)
            r.add(String.format(Locale.ROOT, "%08x", raw[i]));
        return r;
    }

    static Object random(Random r) throws Exception {
        return List.of(
            String.format(Locale.ROOT, "%016x", ((AtomicLong)get(r, Random.class, "seed")).get()),
            get(r, Random.class, "haveNextNextGaussian"),
            d((Double)get(r, Random.class, "nextNextGaussian")));
    }

    static Object gl() {
        FloatBuffer b = BufferUtils.createFloatBuffer(16);
        GL11.glGetFloat(GL11.GL_MODELVIEW_MATRIX, b);
        List<String> matrix = new ArrayList<>();
        for (int i = 0; i < 16; ++i)
            matrix.add(f(b.get(i)));
        GL11.glGetFloat(GL11.GL_CURRENT_COLOR, b);
        List<String> color = new ArrayList<>();
        for (int i = 0; i < 4; ++i)
            color.add(f(b.get(i)));
        return ConstructorJson.map(
            "modelview", matrix, "matrix_mode", GL11.glGetInteger(GL11.GL_MATRIX_MODE),
            "modelview_depth", GL11.glGetInteger(GL11.GL_MODELVIEW_STACK_DEPTH), "lighting",
            GL11.glIsEnabled(GL11.GL_LIGHTING), "shader", GL11.glGetInteger(35725), "color", color,
            "texture_enabled", GL11.glIsEnabled(GL11.GL_TEXTURE_2D));
    }

    static Object state() throws Exception {
        return ConstructorJson.map(
            "cv", primitive(observedCv, cv.class), "nw", primitive(tess, nw.class), "bounds",
            bounds(), "words", words(288), "backing_length",
            ((int[])get(tess, nw.class, "g")).length, "cv_present",
            get(renderer, gn.class, "a") != null, "world_random", random(world.r), "actor_random",
            random(actor.bs), "world_events", worldEvents, "gl", gl());
    }

    static void nibble(wi n, int x, int y, int z, int v) {
        n.a(x & 15, y, z & 15, v);
    }

    static void prepareLights(int[] p) throws Exception {
        for (int x = -1; x <= 1; ++x)
            for (int z = -1; z <= 1; ++z) {
                lm c = world.c(x, z);
                Arrays.fill(c.b, (byte)0);
                Arrays.fill(c.e.a, (byte)0);
                Arrays.fill(c.f.a, (byte)0);
                Arrays.fill(c.g.a, (byte)0);
                Arrays.fill(c.h, (byte)0);
                c.i = 0;
            }
        double[] position = POSITION[p[17]];
        int x = in.b(position[0]), y = in.b(position[1]), z = in.b(position[2]);
        int[] levels = p[14] == 0   ? new int[] {0, 0, 0, 0, 0, 0, 0}
                       : p[14] == 2 ? new int[] {15, 0, 2, 4, 6, 8, 10}
                                    : new int[] {2, 3, 5, 7, 9, 11, 13};
        int[][] offset = {{0, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1},
                          {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}};
        for (int i = 0; i < offset.length; ++i) {
            int a = x + offset[i][0], b = y + offset[i][1], c = z + offset[i][2];
            nibble(world.c(a >> 4, c >> 4).g, a, b, c, levels[i]);
        }
        world.f = 0;
        if (p[14] == 3)
            world.t.f[3] = Float.intBitsToFloat(0x7fc12345);
        if (p[14] == 4)
            world.t.f[2] = Float.intBitsToFloat(0x7fc12345);
    }

    static final class Access implements pm {
        public void a(int x, int y, int z) {
            ++worldEvents;
        }

        public void b(int x, int y, int z, int a, int b, int c) {
            ++worldEvents;
        }

        public void a(String n, double x, double y, double z, float v, float p) {
            ++worldEvents;
        }

        public void a(sn e) {
            ++worldEvents;
        }

        public void b(sn e) {
            ++worldEvents;
        }

        public void a(String n, double x, double y, double z, double a, double b, double c) {
            ++worldEvents;
        }

        public void e() {
            ++worldEvents;
        }

        public void a(String n, int x, int y, int z) {
            ++worldEvents;
        }

        public void a(int x, int y, int z, ow e) {
            ++worldEvents;
        }

        public void a(gs p, int e, int x, int y, int z, int d) {
            ++worldEvents;
        }
    }

    static void denial(String kind, String target, int port) {
        List<String> frames = new ArrayList<>();
        for (StackTraceElement frame : Thread.currentThread().getStackTrace())
            frames.add(frame.getClassName() + "." + frame.getMethodName());
        setupDenials.add(ConstructorJson.map("kind", kind, "target", target, "port", port,
                                           "active", active, "frames", frames));
    }

    @SuppressWarnings("removal")
    static final class Guard extends SecurityManager {
        public void checkPermission(Permission p) {
        }

        public void checkConnect(String h, int p) {
            ++network; if (active >= 0) ++activeNetwork; denial("connect", h, p);
            throw new SecurityException("network denied");
        }

        public void checkListen(int p) {
            ++network;
            throw new SecurityException("listen denied");
        }

        public void checkExec(String n) {
            ++execs; if (active >= 0) ++activeExecs; denial("exec", n, 0);
            throw new SecurityException("exec denied");
        }

        public void checkLink(String n) {
            links.add(n);
            boolean lwjgl = Path.of(n).isAbsolute() &&
                            Path.of(n).normalize().equals(natives.resolve("liblwjgl64.so"));
            boolean jdk = Set.of("jawt", "awt_xawt", "awt", "awt_headless", "fontmanager", "freetype", "lcms", "zip",
                                 "nio", "net")
                              .contains(n);
            if (!jdk && Path.of(n).isAbsolute()) {
                Path library = Path.of(n).normalize();
                Path jdkLib = Path.of(System.getProperty("java.home"), "lib").toAbsolutePath().normalize();
                jdk = library.getParent().equals(jdkLib) &&
                    Set.of("libjawt.so", "libawt_xawt.so", "libawt.so", "libawt_headless.so", "libfontmanager.so", "libfreetype.so",
                           "liblcms.so", "libzip.so", "libnio.so", "libnet.so")
                       .contains(library.getFileName().toString());
            }
            need(lwjgl || jdk, "unexpected native link " + n);
        }

        public void checkWrite(String n) {
            if (!Path.of(n).toAbsolutePath().normalize().startsWith(directory)) {
                ++deniedWrites; System.err.println("DENIED_WRITE " + n);
                throw new SecurityException("outside private work");
            }
        }

        public void checkDelete(String n) {
            checkWrite(n);
        }
    }

    @SuppressWarnings("removal")
    public static void main(String[] args) throws Exception {
        need(args.length == 5, "archive work natives profiles classes");
        archive = Path.of(args[0]).toRealPath();
        directory = Path.of(args[1]).toRealPath();
        natives = Path.of(args[2]).toRealPath();
        System.setSecurityManager(new Guard());
        for (String name : Files.readAllLines(Path.of(args[4]), StandardCharsets.US_ASCII)) {
            Class<?> c = Class.forName(name.replace('/', '.'), false,
                                       FallingObservation.class.getClassLoader());
            need(Path.of(c.getProtectionDomain().getCodeSource().getLocation().toURI())
                     .toRealPath()
                     .equals(archive),
                 "unchanged original origin " + name);
        }
        Pbuffer context = null;
        try {
            app = new kq(null, null, null, 854, 480, false, null);
            field(Minecraft.class, "Z").set(app, directory.toFile());
            app.k = new gr("FallingDraw", "-");
            app.z = new kv();
            context = new Pbuffer(32, 32, new PixelFormat().withAlphaBits(8), null, null);
            context.makeCurrent();
            System.out.println("FALLING_DEVICE " +
                               ConstructorJson.json(ConstructorJson.map(
                                   "vendor", GL11.glGetString(GL11.GL_VENDOR), "renderer",
                                   GL11.glGetString(GL11.GL_RENDERER), "version",
                                   GL11.glGetString(GL11.GL_VERSION), "hidden_pbuffer", true)));
            ik packs = new ik(app, directory.toFile());
            engine = new ji(packs, app.z);
            app.p = engine;
            engine.b("/terrain.png");
            tess = nw.a;
            int[] backing = (int[])get(tess, nw.class, "g");
            need(backing.length == 2097152, "actual constructor NW backing");
            int count = 0;
            for (String line : Files.readAllLines(Path.of(args[3]), StandardCharsets.US_ASCII)) {
                int[] p = Arrays.stream(line.split(" ")).mapToInt(Integer::parseInt).toArray();
                need(p.length == 20 && p[0] == count, "literal ordered profiles");
                world = new fd(new wy(), "FallingDraw", xa.a(0), 23L);
                prepareLights(p);
                app.f = world;
                camera = new dc(app, world, app.k, 0);
                app.h = camera;
                app.i = camera;
                manager = th.a;
                manager.a(world, engine, null, camera, app.z, .375f);
                world.a(new Access());
                worldEvents = 0;
                double[] position = POSITION[p[17]];
                actor = new ju(p[3] == 0 ? world : null, position[0], position[1], position[2],
                               p[16] == 12 ? 256 : p[2]);
                wrongActor = p[16] == 11 ? new hl(world) : null;
                renderer = (gn)manager.a(actor);
                need(renderer.getClass() == gn.class, "actual registered GN");
                observedCv = (cv)get(renderer, gn.class, "a");
                block = uu.m[p[2]];
                need(block != null && block.bn == p[2], "actual registered Block");
                float[] box = BOX[p[4]];
                block.a(box[0], box[1], box[2], box[3], box[4], box[5]);
                int emission = uu.s[p[2]];
                uu.s[p[2]] = p[15];
                field(cv.class, "d").setInt(observedCv, p[5]);
                field(cv.class, "e").setBoolean(observedCv, p[6] != 0);
                field(cv.class, "m").setBoolean(observedCv, p[7] != 0);
                for (int i = 0; i < 6; ++i)
                    field(cv.class, new String[] {"g", "h", "i", "j", "k", "l"}[i])
                        .setInt(observedCv, p[8 + i]);
                for (int i = 0; i < LIGHT.length; ++i)
                    field(cv.class, LIGHT[i]).setFloat(observedCv, (i + 1) * .03125f);
                for (int i = 0; i < COLORS.length; ++i)
                    field(cv.class, COLORS[i]).setFloat(observedCv, (i + 1) * .015625f);
                for (int i = 0; i < FLAGS.length; ++i)
                    field(cv.class, FLAGS[i]).setBoolean(observedCv, (i & 1) != 0);
                Arrays.fill(backing, 0, 512, 0x5a6b7c8d);
                field(nw.class, "g").set(tess, p[16] == 4 ? new int[4] : backing);
                tess.b(0, 0, 0);
                if (p[16] == 3)
                    tess.b();
                if (p[16] == 13)
                    uu.m[p[2]] = null;
                if (p[16] == 15)
                    field(gn.class, "a").set(renderer, null);
                if (p[16] == 16)
                    manager.e = null;
                world.r.setSeed(2468);
                actor.bs.setSeed(38);
                GL11.glMatrixMode(GL11.GL_MODELVIEW);
                GL11.glLoadIdentity();
                GL11.glColor4f(.125f, .25f, .5f, .75f);
                if (p[19] == 0)
                    GL11.glDisable(GL11.GL_LIGHTING);
                else
                    GL11.glEnable(GL11.GL_LIGHTING);
                need(GL11.glGetError() == 0, "prepared GL state");
                Object before = state();
                boolean returned = false;
                String exception = "NONE", message = null;
                List<String> frames = new ArrayList<>();
                double[] rp = RENDER[p[18]];
                active = count;
                try {
                    if (p[1] == 0)
                        observedCv.a(p[16] == 1 ? null : block, p[3] == 0 ? world : null,
                                     in.b(position[0]), in.b(position[1]), in.b(position[2]));
                    else if (p[1] == 1)
                        renderer.a(p[16] == 10 ? null : actor, rp[0], rp[1], rp[2], 13.25f, .375f);
                    else
                        ((bw)renderer)
                            .a(wrongActor == null ? actor : wrongActor, rp[0], rp[1], rp[2], 13.25f,
                               .375f);
                    returned = true;
                } catch (Throwable failure) {
                    exception = failure.getClass().getName().replace('.', '/');
                    message = failure.getMessage();
                    for (StackTraceElement frame : failure.getStackTrace()) {
                        if (frame.getClassName().equals("FallingObservation") &&
                            frame.getMethodName().equals("main"))
                            break;
                        frames.add(frame.getClassName() + "." + frame.getMethodName());
                    }
                } finally {
                    active = -1;
                }
                List<Integer> input = new ArrayList<>();
                for (int v : p)
                    input.add(v);
                System.out.println(
                    "FALLING " +
                    ConstructorJson.json(ConstructorJson.map(
                        "schema", "FALLING_DRAW_RAW_V1", "case", count, "input", input, "returned",
                        returned, "exception", exception, "exception_message", message,
                        "exception_frames", frames, "before", before, "after", state(), "gl_error",
                        GL11.glGetError())));
                if ((Boolean)get(tess, nw.class, "w"))
                    tess.a();
                while (GL11.glGetInteger(GL11.GL_MODELVIEW_STACK_DEPTH) > 1)
                    GL11.glPopMatrix();
                field(nw.class, "g").set(tess, backing);
                uu.m[p[2]] = block;
                uu.s[p[2]] = emission;
                field(gn.class, "a").set(renderer, observedCv);
                manager.e = engine;
                ++count;
            }
            need(count == 24 && activeNetwork == 0 && deniedWrites == 0 && activeExecs == 0,
                 "complete guarded source calls count="+count+" network="+network+" writes="+deniedWrites+" exec="+execs);
            System.out.println("FALLING_SETUP_DENIALS " + ConstructorJson.json(ConstructorJson.map(
                "network", network, "execs", execs, "active_network", activeNetwork,
                "active_execs", activeExecs, "writes", deniedWrites, "denials", setupDenials)));
            System.out.println("FALLING_COMPLETE profiles=24 network=" + network +
                               " denied_writes=0 exec=" + execs +
                               " active_network=0 active_execs=0 raw_allocations=0 source_replacements=0");
        } finally {
            if (app != null) {
                app.J = false;
                for (Thread t : Thread.getAllStackTraces().keySet())
                    if (t.getName().equals("Timer hack thread")) {
                        t.interrupt();
                        t.join(2000);
                        need(!t.isAlive(), "Timer retirement");
                    }
            }
            if (context != null)
                context.destroy();
        }
    }
}
