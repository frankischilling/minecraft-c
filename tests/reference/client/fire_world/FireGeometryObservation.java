
import java.lang.reflect.Field;
import java.nio.file.Path;
import java.security.Permission;
import java.util.Arrays;
import java.util.Locale;

/** Observe a bounded set of actual Beta 1.7.3 Fire block draws before flushing NW. */
public final class FireGeometryObservation {
    private static final int[][] CASES = {
        // x, y, z, below ID, combustible attachment mask, texture override, saved block light
        {8, 64, 8, 1, 0, -1, 15}, {8, 64, 8, 31, 31, -1, 9},
        {8, 64, 8, 0, 0, -1, 0}, {8, 64, 8, 0, 1, -1, 1},
        {9, 64, 8, 0, 2, -1, 3}, {10, 64, 8, 0, 4, -1, 6},
        {11, 64, 8, 0, 8, -1, 8}, {8, 64, 8, 0, 16, -1, 9},
        {9, 64, 8, 0, 16, -1, 12}, {9, 65, 9, 0, 31, -1, 15},
        {8, 64, 8, 0, 15, 247, 4}, {8, 64, 8, 44, 0, -1, 0},
        {8, 64, 8, 1, 31, 247, 0}, {9, 64, 8, 0, 18, 48, 10},
    };
    private static final int[][] OFFSETS = {
        {-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}
    };

    private static int index(int x, int y, int z) {
        return (x << 11) | (z << 7) | y;
    }

    private static Field field(Class<?> type, String name) throws Exception {
        Field result = type.getDeclaredField(name);
        result.setAccessible(true);
        return result;
    }

    @SuppressWarnings("removal")
    public static void main(String[] args) throws Exception {
        Locale.setDefault(Locale.ROOT);
        Path jar = Path.of(args[0]).toRealPath();
        System.setSecurityManager(new SecurityManager() {
            @Override public void checkPermission(Permission permission) {}
            @Override public void checkConnect(String host, int port) {
                throw new AssertionError("Unexpected network access");
            }
            @Override public void checkListen(int port) {
                throw new AssertionError("Unexpected listener");
            }
            @Override public void checkWrite(String file) {
                throw new AssertionError("Unexpected file writing");
            }
            @Override public void checkDelete(String file) {
                throw new AssertionError("Unexpected file deletion");
            }
            @Override public void checkLink(String library) {
                throw new AssertionError("Unexpected native library");
            }
            @Override public void checkExec(String command) {
                throw new AssertionError("Unexpected subprocess");
            }
        });
        for (Class<?> type : new Class<?>[]{cv.class, ew.class, fd.class, lm.class, nw.class,
                                           uu.class, yq.class, wy.class}) {
            if (!Path.of(type.getProtectionDomain().getCodeSource().getLocation().toURI())
                     .toRealPath().equals(jar))
                throw new AssertionError("Wrong original class origin");
        }
        fd world = new fd(new wy(), "FireGeometryReference", xa.a(0), 23L);
        lm chunk = world.c(0, 0);
        ew cache = new ew(world, 0, 0, 0, 15, 127, 15);
        nw tessellator = nw.a;
        Field position = field(nw.class, "o");
        int[] words = (int[])field(nw.class, "g").get(tessellator);
        field(fd.class, "f").setInt(world, 3);

        tessellator.b();
        for (int[] operands : CASES) {
            int x = operands[0], y = operands[1], z = operands[2];
            Arrays.fill(chunk.b, (byte)0);
            Arrays.fill(chunk.f.a, (byte)0);
            Arrays.fill(chunk.g.a, (byte)0);
            chunk.b[index(x, y, z)] = 51;
            chunk.b[index(x, y - 1, z)] = (byte)operands[3];
            for (int i = 0; i < OFFSETS.length; ++i) {
                if ((operands[4] & (1 << i)) != 0) {
                    int[] offset = OFFSETS[i];
                    chunk.b[index(x + offset[0], y + offset[1], z + offset[2])] = 5;
                }
            }
            chunk.g.a(x, y, z, operands[6]);
            cv renderer = new cv(cache);
            field(cv.class, "d").setInt(renderer, operands[5]);
            tessellator.b(-(double)x, -(double)y, -(double)z);
            int before = position.getInt(tessellator);
            if (!renderer.f(uu.as, x, y, z))
                throw new AssertionError("The original Fire renderer did not return true");
            int after = position.getInt(tessellator);
            System.out.print("FIRE_GEOMETRY");
            for (int operand : operands)
                System.out.print(" " + operand);
            System.out.print(" " + ((after - before) / 8));
            for (int i = before; i < after; ++i)
                System.out.printf(" %08x", words[i]);
            System.out.println();
        }
    }
}
