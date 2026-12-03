BEGIN_ATOMIC_MACHINE(BadPackedFields, std::uint8_t)
  STATE(Idle)
  INIT(Idle)
  FIELD(count, 4, Checked)
#if defined(DUPLICATE_RULE)
  FIELD(generation, 1, Wrapping)
  OP_FIELDS(Advance, Idle, Idle,
            FIELD_RULE(count, Any, Inc), FIELD_RULE(count, Any, Dec))
#else
  // 1 mode bit plus 8 field bits cannot fit in the 8-bit word.
  FIELD(generation, 4, Wrapping)
  OP_FIELDS(Advance, Idle, Idle, FIELD_RULE(generation, Any, Inc))
#endif
END_ATOMIC_MACHINE
