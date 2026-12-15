import java.io.InputStream;
import java.nio.file.Path;
import java.security.MessageDigest;
import java.util.HexFormat;
import java.util.Locale;

/** Calls the unchanged Entity distance and Monster attack methods. */
public final class CreatureDistanceObservation {
    private static final double[][] DELTAS = {
        {1.9999999049240009, 0.00054799998766305873},
        {1.9999962612772380, 0.0038359975329896258},
        {2.0, 0.0},
        {1.5, 0.0}
    };

    public static void main(String[] args) throws Exception {
        Locale.setDefault(Locale.ROOT);
        Path jar = Path.of(args[0]).toRealPath();
        for (int sample = 0; sample < DELTAS.length; ++sample) {
            uz actor = new uz(null);
            wh target = new wh(null);
            actor.e(0.0, 0.0, 0.0);
            target.e(DELTAS[sample][0], DELTAS[sample][1], 0.0);
            float distance = target.f(actor);
            boolean returned = false;
            boolean hurtEntered = false;
            try {
                actor.a((sn) target, distance);
                returned = true;
            } catch (NullPointerException failure) {
                StackTraceElement site = failure.getStackTrace()[0];
                if (!site.getClassName().equals("ls") || !site.getMethodName().equals("a"))
                    throw failure;
                hurtEntered = true;
            }
            System.out.printf(
                "DISTANCE {\"sample\":%d,\"x\":\"%016x\",\"y\":\"%016x\","
                + "\"distance\":\"%08x\",\"below_two\":%s,\"cooldown\":%d,"
                + "\"hurt_entered\":%s,\"returned\":%s,\"target_health\":%d}%n",
                sample, Double.doubleToRawLongBits(DELTAS[sample][0]),
                Double.doubleToRawLongBits(DELTAS[sample][1]),
                Float.floatToRawIntBits(distance), distance < 2.0f, actor.ae,
                hurtEntered, returned, target.Y);
        }
        for (Class<?> type : new Class<?>[] {sn.class, in.class, ii.class, gz.class,
                                             uz.class, wh.class, ls.class}) {
            Path origin = Path.of(type.getProtectionDomain().getCodeSource().getLocation().toURI())
                .toRealPath();
            if (!origin.equals(jar))
                throw new AssertionError("foreign game class " + type.getName());
            try (InputStream stream = type.getResourceAsStream("/" + type.getName() + ".class")) {
                System.out.println("BIND " + type.getName() + " "
                    + HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256")
                        .digest(stream.readAllBytes())));
            }
        }
        System.out.println("Original Creature distance: 4 samples");
    }
}
