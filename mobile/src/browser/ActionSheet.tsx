import type { LucideIcon } from 'lucide-react-native';
import { useRef } from 'react';
import { Modal, Platform, Pressable, StyleSheet, Text, View } from 'react-native';
import { useSafeAreaInsets } from 'react-native-safe-area-context';

import { COLUMN_WIDTH, colors, radius } from './theme';

export type SheetAction = {
  label: string;
  icon: LucideIcon;
  onPress: () => void;
  destructive?: boolean;
  // Set when onPress brings up a system sheet. iOS presents it from whatever
  // is on top, and drops it if that's this menu on its way out.
  afterClose?: boolean;
};

type Props = {
  visible: boolean;
  title?: string;
  subtitle?: string;
  actions: SheetAction[];
  onClose: () => void;
};

export function ActionSheet({ visible, title, subtitle, actions, onClose }: Props) {
  const insets = useSafeAreaInsets();
  const pending = useRef<(() => void) | null>(null);

  // Only iOS reports the dismissal, and only iOS needs to wait for it.
  const runPending = () => {
    const action = pending.current;
    pending.current = null;
    action?.();
  };

  return (
    <Modal
      visible={visible}
      transparent
      animationType="fade"
      onRequestClose={onClose}
      onDismiss={runPending}
    >
      <View
        accessibilityViewIsModal
        style={[styles.backdrop, { paddingLeft: 10 + insets.left, paddingRight: 10 + insets.right }]}
      >
        {/* Behind the menu, not around it, or VoiceOver would read the whole
            menu as one element and never reach its buttons. */}
        <Pressable
          style={StyleSheet.absoluteFill}
          onPress={onClose}
          accessibilityRole="button"
          accessibilityLabel="Close menu"
        />
        <View style={[styles.sheet, { marginBottom: insets.bottom + 8 }]}>
          {title ? (
            <View style={styles.header}>
              <Text style={styles.title} numberOfLines={1}>
                {title}
              </Text>
              {subtitle ? (
                <Text style={styles.subtitle} numberOfLines={1}>
                  {subtitle}
                </Text>
              ) : null}
            </View>
          ) : null}
          {actions.map(({ label, icon: Icon, onPress, destructive, afterClose }, i) => (
            <Pressable
              key={label}
              accessibilityRole="button"
              style={({ pressed }) => [
                styles.row,
                i > 0 || title ? styles.rowDivider : null,
                pressed && styles.rowPressed,
              ]}
              onPress={() => {
                if (afterClose && Platform.OS === 'ios') pending.current = onPress;
                onClose();
                if (!pending.current) onPress();
              }}
            >
              <Text style={[styles.label, destructive && styles.destructive]}>{label}</Text>
              <Icon size={20} color={destructive ? colors.danger : colors.textSecondary} />
            </Pressable>
          ))}
        </View>
      </View>
    </Modal>
  );
}

const styles = StyleSheet.create({
  backdrop: {
    flex: 1,
    justifyContent: 'flex-end',
    backgroundColor: 'rgba(0,0,0,0.45)',
  },
  sheet: {
    width: '100%',
    maxWidth: COLUMN_WIDTH,
    alignSelf: 'center',
    backgroundColor: colors.raised,
    borderRadius: radius.card + 4,
    overflow: 'hidden',
  },
  header: { paddingHorizontal: 18, paddingVertical: 12 },
  title: { color: colors.text, fontSize: 15, fontWeight: '600' },
  subtitle: { color: colors.textTertiary, fontSize: 13, marginTop: 2 },
  row: {
    flexDirection: 'row',
    alignItems: 'center',
    justifyContent: 'space-between',
    paddingHorizontal: 18,
    paddingVertical: 15,
  },
  rowDivider: { borderTopWidth: StyleSheet.hairlineWidth, borderTopColor: colors.border },
  rowPressed: { backgroundColor: colors.fill },
  label: { color: colors.text, fontSize: 16 },
  destructive: { color: colors.danger },
});
