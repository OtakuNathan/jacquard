BEGIN_ATOMIC_MACHINE(PackedFixture, unsigned char)
  STATE(Open)
  STATE(Held)
  INIT(Open)
  EXCLUSIVE(Held)
  FIELD(count, 2, Checked)
  FIELD(stamp, 1, Wrapping)

  OP_FIELDS(Add, Open, Open, FIELD_RULE(count, Any, Inc))
  OP_FIELDS(Claim, Open, Held,
            FIELD_RULE(count, NonZero, Dec), FIELD_RULE(stamp, Any, Inc))
  OP_FIELDS_TOKEN(Release, Held, Open, FIELD_RULE(count, Any, Keep))
END_ATOMIC_MACHINE
