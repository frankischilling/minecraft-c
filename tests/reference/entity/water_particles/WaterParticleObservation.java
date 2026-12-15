import java.lang.reflect.Field;
import java.util.List;
import java.util.Map;

/** Runs deterministic tick components on real, unchanged client classes. */
public final class WaterParticleObservation {
    private static Object field(Class<?> owner, Object target, String name)
            throws ReflectiveOperationException {
        Field field = owner.getDeclaredField(name);
        field.setAccessible(true);
        return field.get(target);
    }

    @SuppressWarnings("unchecked")
    private static lm installChunk(fd world) throws ReflectiveOperationException {
        Object provider = field(fd.class, world, "v");
        Map<Integer, lm> cache = (Map<Integer, lm>) field(ok.class, provider, "e");
        List<lm> loaded = (List<lm>) field(ok.class, provider, "f");
        cache.clear();
        loaded.clear();
        lm chunk = new lm(world, new byte[32768], -1, -1);
        chunk.n = true;
        cache.put(yy.a(-1, -1), chunk);
        loaded.add(chunk);
        return chunk;
    }

    public static void main(String[] args) throws Exception {
        fd world = new fd(new wy(), "WaterParticleReference", xa.a(0), 23L);
        lm chunk = installChunk(world);
        int[][] cases = {
            // Bubble, block ID, metadata, lifetime, position quarter
            {1, 9, 0, 1, 2}, {1, 8, 3, 0, 2}, {1, 9, 0, Integer.MIN_VALUE, 2},
            {1, 0, 0, 4, 2}, {1, 11, 0, 4, 2}, {1, 1, 0, 4, 2},
            {0, 0, 0, 4, 2}, {0, 0, 0, 0, 2}, {0, 9, 0, 4, 2},
            {0, 9, 7, 4, 2}, {0, 9, 8, 4, 2}, {0, 9, 1, 4, 3},
            {0, 11, 0, 4, 2}, {0, 1, 0, 4, 2}, {0, 0, 0, 0, 2},
        };
        for (int index = 0; index < cases.length; ++index) {
            int[] row = cases[index];
            int cell = (15 << 11) | (15 << 7) | 64;
            chunk.b[cell] = (byte) row[1];
            chunk.e.a[cell >>> 1] = (byte) row[2];
            double y = 64.0 + row[4] * .25;
            xw p = row[0] != 0 ? new cr(world, -.5, y, -.5, 0, 0, 0)
                               : new sy(world, -.5, y, -.5, 0, 0, 0);
            // Authored no-clip state isolates movement and the actual World reads.
            p.bq = true;
            // The expired grounded row still draws Math.random and damps X/Z.
            p.aX = index == 14;
            p.e = 17;
            p.f = row[3];
            p.aP = .125;
            p.aQ = .0625;
            p.aR = -.125;
            p.w_();
            System.out.printf("%d %d %d %d %016x %016x %016x %016x %016x %016x%n",
                index, p.be ? 1 : 0, p.e, p.f, Double.doubleToRawLongBits(p.aM),
                Double.doubleToRawLongBits(p.aN), Double.doubleToRawLongBits(p.aO),
                Double.doubleToRawLongBits(p.aP), Double.doubleToRawLongBits(p.aQ),
                Double.doubleToRawLongBits(p.aR));
        }
    }
}
