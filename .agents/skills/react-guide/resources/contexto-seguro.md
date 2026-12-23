const NotificationContext =
  createContext<NotificationContextValue | null>(null);

export function useNotification(): NotificationContextValue {
  const context = useContext(NotificationContext);

  if (!context) {
    throw new Error(
      "useNotification debe usarse dentro de un <NotificationProvider>"
    );
  }

  return context;
}