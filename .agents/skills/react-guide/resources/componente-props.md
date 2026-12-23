interface ItemCardProps {
  readonly item: ItemData;
  readonly isSelected?: boolean;
  readonly onSelect: (id: string) => void;
  readonly onRemove: (id: string) => void;
}

export function ItemCard({
  item,
  isSelected = false,
  onSelect,
  onRemove,
}: ItemCardProps) {
  return (
    <div className={isSelected ? "selected" : ""}>
      <button type="button" onClick={() => onSelect(item.id)}>
        {item.label}
      </button>
      <button type="button" onClick={() => onRemove(item.id)}>
        Eliminar
      </button>
    </div>
  );
}